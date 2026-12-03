#include "HttpServer.h"
#include "HtmlRenderer.h"
#include "SmartHome.h"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdint>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {
volatile std::sig_atomic_t keepRunning = 1;

void stopServer(int) { keepRunning = 0; }

std::string urlDecode(const std::string& input) {
    std::string output;
    output.reserve(input.size());
    for (std::size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '+') output += ' ';
        else if (input[i] == '%' && i + 2 < input.size()) {
            const auto hexValue = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            const int high = hexValue(input[i+1]);
            const int low = hexValue(input[i+2]);
            if (high >= 0 && low >= 0) {
                output += static_cast<char>((high << 4) | low);
                i += 2;
            } else output += input[i];
        } else output += input[i];
    }
    return output;
}

std::string field(const HttpRequest& request, const std::string& key, const std::string& fallback = "") {
    const auto it = request.form.find(key);
    return (it == request.form.end() || it->second.empty()) ? fallback : it->second.back();
}

int safeInt(const HttpRequest& request, const std::string& key, int fallback, int minimum, int maximum) {
    try {
        const std::string value = field(request, key);
        if (value.empty()) return fallback;
        std::size_t used = 0;
        const long parsed = std::stol(value, &used);
        if (used != value.size() || parsed < minimum || parsed > maximum) return fallback;
        return static_cast<int>(parsed);
    } catch (...) { return fallback; }
}

double safeDouble(const HttpRequest& request, const std::string& key, double fallback, double minimum, double maximum) {
    try {
        const std::string value = field(request, key);
        if (value.empty()) return fallback;
        std::size_t used = 0;
        const double parsed = std::stod(value, &used);
        if (used != value.size() || parsed < minimum || parsed > maximum) return fallback;
        return parsed;
    } catch (...) { return fallback; }
}

HomeState restoreState(const HttpRequest& request) {
    HomeState state = SmartHome::demoState();
    const int count = safeInt(request, "device_count", -1, 0, 30);
    if (count < 0) return state;

    state.appliances.clear();
    state.capacityWatts = safeInt(request, "capacity", 3000, 500, 50000);
    state.automaticMode = field(request, "mode", "AUTO") != "MANUAL";
    state.elapsedHours = safeDouble(request, "elapsed", 0.0, 0.0, 100000.0);
    state.energyWh = safeDouble(request, "energy_wh", 0.0, 0.0, 1000000000.0);
    state.peakWatts = safeInt(request, "peak", 0, 0, 1000000);
    state.totalShed = safeInt(request, "total_shed", 0, 0, 1000000);
    state.nextId = safeInt(request, "next_id", count + 1, 1, 1000000);

    for (int i = 0; i < count; ++i) {
        const std::string prefix = "d" + std::to_string(i) + "_";
        const int id = safeInt(request, prefix + "id", i + 1, 1, 1000000);
        const std::string name = field(request, prefix + "name", "Appliance");
        const int watts = safeInt(request, prefix + "watts", 100, 1, 20000);
        const int priority = safeInt(request, prefix + "priority", 2, 1, 3);
        const bool on = field(request, prefix + "on", "0") == "1";
        if (!name.empty() && name.size() <= 32) state.appliances.push_back({id, name, watts, priority, on});
    }

    state.history.clear();
    const int historyCount = safeInt(request, "history_count", 0, 0, 12);
    for (int i = 0; i < historyCount; ++i)
        state.history.push_back(safeInt(request, "h" + std::to_string(i), 0, 0, 1000000));
    if (state.history.empty()) state.history.push_back(SmartHome::currentDemand(state));

    state.events.clear();
    const int eventCount = safeInt(request, "event_count", 0, 0, 8);
    for (int i = 0; i < eventCount; ++i) {
        const std::string event = field(request, "e" + std::to_string(i));
        if (!event.empty()) state.events.push_back(event.substr(0, 220));
    }
    return state;
}

std::string jsonHealth() {
    return "{\"status\":\"ok\",\"service\":\"gridwise-cpp\",\"language\":\"C++17\"}";
}

HttpResponse htmlResponse(const HomeState& state, const std::string& page, const std::string& notice = "") {
    HttpResponse response;
    response.body = renderDashboard(state, page, notice);
    response.extraHeaders = "Cache-Control: no-store\r\n";
    return response;
}

HttpResponse downloadResponse(const std::string& content, const std::string& type, const std::string& filename) {
    HttpResponse response;
    response.contentType = type;
    response.body = content;
    response.extraHeaders = "Content-Disposition: attachment; filename=\"" + filename + "\"\r\nCache-Control: no-store\r\n";
    return response;
}

std::string statusText(int status) {
    if (status == 200) return "OK";
    if (status == 204) return "No Content";
    if (status == 400) return "Bad Request";
    if (status == 404) return "Not Found";
    if (status == 405) return "Method Not Allowed";
    if (status == 413) return "Payload Too Large";
    return "Internal Server Error";
}

bool sendAll(int socketFd, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
#ifdef MSG_NOSIGNAL
        const ssize_t count = send(socketFd, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
#else
        const ssize_t count = send(socketFd, data.data() + sent, data.size() - sent, 0);
#endif
        if (count <= 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}

void respond(int client, const HttpResponse& response) {
    std::ostringstream headers;
    headers << "HTTP/1.1 " << response.status << ' ' << statusText(response.status) << "\r\n"
            << "Content-Type: " << response.contentType << "\r\n"
            << "Content-Length: " << response.body.size() << "\r\n"
            << "Connection: close\r\n"
            << "X-Content-Type-Options: nosniff\r\n"
            << "Referrer-Policy: no-referrer\r\n"
            << "Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; img-src 'self' data:; form-action 'self'; base-uri 'none'; frame-ancestors 'none'\r\n"
            << response.extraHeaders << "\r\n";
    sendAll(client, headers.str());
    sendAll(client, response.body);
}

bool readHttpRequest(int client, HttpRequest& request, int& errorStatus) {
    constexpr std::size_t MAX_HEADER = 16384;
    constexpr std::size_t MAX_BODY = 65536;
    std::string raw;
    char buffer[4096];
    std::size_t headerEnd = std::string::npos;
    std::size_t contentLength = 0;

    while (headerEnd == std::string::npos) {
        const ssize_t n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) return false;
        raw.append(buffer, static_cast<std::size_t>(n));
        if (raw.size() > MAX_HEADER) { errorStatus = 413; return false; }
        headerEnd = raw.find("\r\n\r\n");
    }

    const std::string header = raw.substr(0, headerEnd);
    std::istringstream headerStream(header);
    std::string requestLine;
    if (!std::getline(headerStream, requestLine)) { errorStatus = 400; return false; }
    if (!requestLine.empty() && requestLine.back() == '\r') requestLine.pop_back();
    std::istringstream firstLine(requestLine);
    std::string version;
    if (!(firstLine >> request.method >> request.path >> version)) { errorStatus = 400; return false; }

    std::string line;
    while (std::getline(headerStream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string name = line.substr(0, colon);
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::string value = line.substr(colon + 1);
        while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) value.erase(value.begin());
        if (name == "content-length") {
            try { contentLength = static_cast<std::size_t>(std::stoul(value)); }
            catch (...) { errorStatus = 400; return false; }
        }
    }
    if (contentLength > MAX_BODY) { errorStatus = 413; return false; }
    const std::size_t bodyStart = headerEnd + 4;
    if (raw.size() > bodyStart) request.body = raw.substr(bodyStart);
    while (request.body.size() < contentLength) {
        const std::size_t remaining = contentLength - request.body.size();
        const ssize_t n = recv(client, buffer, std::min(sizeof(buffer), remaining), 0);
        if (n <= 0) { errorStatus = 400; return false; }
        request.body.append(buffer, static_cast<std::size_t>(n));
    }
    if (request.body.size() > contentLength) request.body.resize(contentLength);
    if (request.path.find('?') != std::string::npos) request.path = request.path.substr(0, request.path.find('?'));
    if (request.method == "POST") request.form = parseFormData(request.body);
    return true;
}

void handleClient(int client) {
    HttpRequest request;
    int errorStatus = 400;
    if (!readHttpRequest(client, request, errorStatus)) {
        HttpResponse response;
        response.status = errorStatus;
        response.body = "Request could not be read.\n";
        response.contentType = "text/plain; charset=utf-8";
        respond(client, response);
        close(client);
        return;
    }
    try {
        respond(client, handleRequest(request));
    } catch (const std::exception& error) {
        std::cerr << "Request error: " << error.what() << '\n';
        HttpResponse response;
        response.status = 500;
        response.body = "The simulator encountered an internal error.\n";
        response.contentType = "text/plain; charset=utf-8";
        respond(client, response);
    }
    close(client);
}
}

std::map<std::string, std::vector<std::string>> parseFormData(const std::string& body) {
    std::map<std::string, std::vector<std::string>> fields;
    std::size_t start = 0;
    while (start <= body.size()) {
        const std::size_t end = body.find('&', start);
        const std::string pair = body.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (!pair.empty()) {
            const std::size_t equals = pair.find('=');
            const std::string key = urlDecode(pair.substr(0, equals));
            const std::string value = equals == std::string::npos ? "" : urlDecode(pair.substr(equals + 1));
            fields[key].push_back(value);
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return fields;
}

HttpResponse handleRequest(const HttpRequest& request) {
    if (request.method == "GET" && request.path == "/healthz") {
        HttpResponse response;
        response.contentType = "application/json; charset=utf-8";
        response.body = jsonHealth();
        return response;
    }
    if (request.method == "GET" && (request.path == "/" || request.path.empty())) {
        return htmlResponse(SmartHome::demoState(), "overview");
    }
    if (request.method != "POST") {
        HttpResponse response;
        response.status = 405;
        response.contentType = "text/plain; charset=utf-8";
        response.body = "Method not allowed.\n";
        response.extraHeaders = "Allow: GET, POST\r\n";
        return response;
    }
    if (request.path != "/") {
        HttpResponse response;
        response.status = 404;
        response.contentType = "text/plain; charset=utf-8";
        response.body = "Not found.\n";
        return response;
    }

    HomeState state = restoreState(request);
    std::string page = field(request, "page", "overview");
    std::string notice;
    const std::string action = field(request, "action");

    if (action == "navigate") {
        page = field(request, "target_page", "overview");
    } else if (action == "toggle") {
        notice = SmartHome::toggleAppliance(state, safeInt(request, "id", -1, 1, 1000000));
        page = "appliances";
    } else if (action == "add") {
        notice = SmartHome::addAppliance(state, field(request, "new_name"),
            safeInt(request, "new_watts", 100, 1, 20000),
            safeInt(request, "new_priority", 2, 1, 3), field(request, "new_on") == "1");
        page = "appliances";
    } else if (action == "remove") {
        notice = SmartHome::removeAppliance(state, safeInt(request, "id", -1, 1, 1000000));
        page = "appliances";
    } else if (action == "set_mode") {
        state.automaticMode = field(request, "new_mode") != "MANUAL";
        notice = state.automaticMode ? "Automatic mode enabled." : "Manual mode enabled. Appliance states will not be changed automatically.";
        SmartHome::addEvent(state, notice);
        if (state.automaticMode && SmartHome::currentDemand(state) > state.capacityWatts)
            notice += " " + SmartHome::runLoadShedding(state);
        else SmartHome::recordDemand(state);
        page = "control";
    } else if (action == "set_capacity") {
        state.capacityWatts = safeInt(request, "new_capacity", state.capacityWatts, 500, 50000);
        notice = "Power capacity updated to " + std::to_string(state.capacityWatts) + " W.";
        SmartHome::addEvent(state, notice);
        if (state.automaticMode && SmartHome::currentDemand(state) > state.capacityWatts)
            notice += " " + SmartHome::runLoadShedding(state);
        else SmartHome::recordDemand(state);
        page = "control";
    } else if (action == "run_shedding") {
        notice = SmartHome::runLoadShedding(state);
        page = field(request, "page", "control");
    } else if (action == "simulate") {
        notice = SmartHome::simulateHours(state, safeDouble(request, "hours", 1.0, 0.0, 24.0));
        page = field(request, "page", "overview");
    } else if (action == "download_txt") {
        return downloadResponse(buildTextReport(state), "text/plain; charset=utf-8", "gridwise-simulation-report.txt");
    } else if (action == "download_csv") {
        return downloadResponse(buildCsvReport(state), "text/csv; charset=utf-8", "gridwise-appliance-report.csv");
    } else if (action == "reset") {
        state = SmartHome::demoState();
        page = "overview";
        notice = "Demo scenario reset to its initial state.";
    }
    return htmlResponse(state, page, notice);
}

int runHttpServer(int port) {
    std::signal(SIGINT, stopServer);
    std::signal(SIGTERM, stopServer);

    const int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        std::cerr << "Could not create socket: " << std::strerror(errno) << '\n';
        return 1;
    }
    int reuse = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "Could not bind port " << port << ": " << std::strerror(errno) << '\n';
        close(server);
        return 1;
    }
    if (listen(server, 64) < 0) {
        std::cerr << "Could not listen: " << std::strerror(errno) << '\n';
        close(server);
        return 1;
    }

    std::cout << "Gridwise C++ server listening on 0.0.0.0:" << port << std::endl;
    while (keepRunning) {
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);
        const int client = accept(server, reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (client < 0) {
            if (errno == EINTR) continue;
            if (!keepRunning) break;
            std::cerr << "Accept failed: " << std::strerror(errno) << '\n';
            continue;
        }
        std::thread(handleClient, client).detach();
    }
    close(server);
    return 0;
}
