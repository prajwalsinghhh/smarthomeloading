#pragma once

#include <map>
#include <string>
#include <vector>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
    std::map<std::string, std::vector<std::string>> form;
};

struct HttpResponse {
    int status{200};
    std::string contentType{"text/html; charset=utf-8"};
    std::string body;
    std::string extraHeaders;
};

std::map<std::string, std::vector<std::string>> parseFormData(const std::string& body);
HttpResponse handleRequest(const HttpRequest& request);
int runHttpServer(int port);
