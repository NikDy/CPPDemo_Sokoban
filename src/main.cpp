#include "app/bootstrap.hpp"
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

    std::uint16_t parsePort(const std::string& text) {
        const int port = std::stoi(text);
        if (port < 1 || port > 65535) throw std::runtime_error("Bad port: " + text);
        return static_cast<std::uint16_t>(port);
    }

    LaunchOptions parseArgs(int argc, char** argv) {
        LaunchOptions options;
        if (argc < 2) return options;

        const std::string mode = argv[1];
        if (mode == "host") {
            if (argc > 2) options.port = parsePort(argv[2]);
        } else if (mode == "client") {
            options.role = game::NetRole::Client;
            if (argc > 2) options.address = argv[2];
            if (argc > 3) options.port = parsePort(argv[3]);
        } else {
            throw std::runtime_error("Usage: game [host [port] | client [ip] [port]]");
        }
        return options;
    }

}

int main(int argc, char** argv) {
    try {
        return bootstrap(parseArgs(argc, argv));
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}