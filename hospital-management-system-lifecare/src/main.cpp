#include "../include/Hospital.h"
#include "../include/HttpServer.h"
#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main(int argc, char* argv[]) {
    int port = 8080;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "--port" || arg == "-p") && i + 1 < argc) {
            port = std::stoi(argv[++i]);
        }
    }

    // Resolve paths relative to executable or current working directory
    std::string webDir = "web";
    std::string dataDir = "data";
    if (!fs::exists(webDir) && fs::exists("../web")) {
        webDir = "../web";
        dataDir = "../data";
    }

    try {
        Hospital hospital("Life Care Hospital", dataDir);
        HttpServer server(hospital, webDir, port);
        server.start();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal server error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
