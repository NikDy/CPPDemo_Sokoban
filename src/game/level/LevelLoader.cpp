#include "LevelLoader.hpp"
#include "../components/Components.hpp"
#include <algorithm>
#include <fstream>
#include <random>
#include <stdexcept>
#include <vector>

namespace game {
    namespace {

        ecs::Entity spawn(ecs::Registry& registry, int x, int y) {
            const ecs::Entity e = registry.create();
            registry.add<GridPosition>(e, x, y);
            return e;
        }

    }

    LevelInfo loadLevel(ecs::Registry& registry, const std::string& path, bool isHost) {
        std::ifstream file(path);
        if (!file) throw std::runtime_error("Cannot open level: " + path);

        LevelInfo info{0, 0};
        std::vector<GridPosition> boxes;
        std::uint16_t nextId = 0; 
        int players[2] = {0, 0};

        std::string line;
        for (int y = 0; std::getline(file, line); ++y) {
            for (int x = 0; x < static_cast<int>(line.size()); ++x) {
                const char c = line[x];
                switch (c) {
                    case '#':
                        registry.add<Wall>(spawn(registry, x, y));
                        break;
                    case '$': {
                        const auto e = spawn(registry, x, y);
                        registry.add<Box>(e);
                        registry.add<NetId>(e, nextId++);
                        registry.add<MoveTiming>(e);
                        boxes.push_back({x, y});
                        break;
                    }
                    case '1':
                    case '2': {
                        const int index = c - '1';
                        const auto e = spawn(registry, x, y);
                        registry.add<Player>(e, static_cast<std::uint8_t>(index));
                        registry.add<NetId>(e, nextId++);
                        ++players[index];
                        break;
                    }
                    case ' ':
                    case '.':
                    case '\r':
                        break;
                    default:
                        throw std::runtime_error("Unknown symbol in level: " + path);
                }
            }
            info.width = std::max(info.width, static_cast<int>(line.size()));
            info.height = y + 1;
        }

        if (players[0] != 1 || players[1] != 1)
            throw std::runtime_error("Level needs exactly one '1' and one '2'");
        if (boxes.empty()) throw std::runtime_error("Level has no boxes");
        if (nextId > 255) throw std::runtime_error("Too many objects for snapshot");

        if (isHost) {
            std::mt19937 rng{std::random_device{}()};
            std::uniform_int_distribution<std::size_t> pick(0, boxes.size() - 1);
            const GridPosition at = boxes[pick(rng)];
            registry.add<SecretExit>(spawn(registry, at.x, at.y));
        }

        registry.each<CurrentLevel>([&](ecs::Entity e, CurrentLevel&) { registry.destroy(e); });
        registry.add<CurrentLevel>(registry.create(), path, info.width, info.height);

        return info;
    }

}