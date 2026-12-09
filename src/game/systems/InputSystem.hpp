#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include <raylib.h>

namespace game {

class InputSystem final : public ecs::ISystem {
    public:
        explicit InputSystem(std::uint8_t localId = 0) : localId_(localId) {}

        void run(ecs::Registry& registry, float) override {
            if (localId_ == 0 && IsKeyPressed(KEY_R))
                registry.add<RestartRequest>(registry.create());

            Direction dir;
            if (!readDirection(dir)) return;

            registry.each<Player>([&](ecs::Entity e, Player& player) {
                if (player.id != localId_) return;                
                if (registry.has<MoveIntent>(e)) registry.get<MoveIntent>(e).dir = dir;
                else                             registry.add<MoveIntent>(e, dir);
            });
        }

    private:
        static bool readDirection(Direction& out) {
            if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))    { out = Direction::Up;    return true; }
            if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))  { out = Direction::Down;  return true; }
            if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))  { out = Direction::Left;  return true; }
            if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) { out = Direction::Right; return true; }
            return false;
        }

        std::uint8_t localId_;
    };

}