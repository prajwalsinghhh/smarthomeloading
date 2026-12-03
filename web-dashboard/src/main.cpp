#include "HttpServer.h"

#include <cstdlib>
#include <iostream>

int main() {
    int port = 80; // Vercel Container Runtime routes to port 80 by default.
    if (const char* envPort = std::getenv("PORT")) {
        try {
            const int parsed = std::stoi(envPort);
            if (parsed > 0 && parsed <= 65535) port = parsed;
        } catch (...) {
            std::cerr << "Invalid PORT value. Using port 80.\n";
        }
    }
    return runHttpServer(port);
}
