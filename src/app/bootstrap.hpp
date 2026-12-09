#pragma once
#include "game/systems/NetworkSystem.hpp"
#include <cstdint>
#include <string>

struct LaunchOptions {
    game::NetRole role = game::NetRole::Host;
    std::string address = "127.0.0.1";
    std::uint16_t port = 7777;
    std::string levelPath = "assets/levels/level1.txt";
    bool showMenu = true;
};

int bootstrap(const LaunchOptions& options);