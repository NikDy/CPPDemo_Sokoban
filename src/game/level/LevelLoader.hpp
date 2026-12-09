#pragma once
#include "../../ecs/Registry.hpp"
#include <string>

namespace game {

    struct LevelInfo { int width; int height; };
    
    LevelInfo loadLevel(ecs::Registry& registry, const std::string& path, bool isHost);

}