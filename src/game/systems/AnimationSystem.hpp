#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include <cmath>

namespace game {

    class AnimationSystem final : public ecs::ISystem {
        public:
            void run(ecs::Registry& registry, float dt) override {
                registry.each<MoveAnimation>([&](ecs::Entity e, MoveAnimation& a) {
                    a.progress += dt / a.seconds;
                    if (a.progress >= 1.0f) registry.remove<MoveAnimation>(e);
                });

                registry.each<GridPosition>([&](ecs::Entity e, GridPosition& p) {
                    if (!registry.has<ShownPosition>(e)) {
                        registry.add<ShownPosition>(e, p.x, p.y);
                        return;
                    }
                    ShownPosition& shown = registry.get<ShownPosition>(e);
                    if (shown.x == p.x && shown.y == p.y) return;

                    const MoveTiming timing =
                        registry.has<MoveTiming>(e) ? registry.get<MoveTiming>(e) : MoveTiming{};
                    const MoveAnimation anim{shown.x, shown.y, 0.0f, timing.step * kTickSeconds};
                    if (registry.has<MoveAnimation>(e)) registry.get<MoveAnimation>(e) = anim;
                    else registry.add<MoveAnimation>(e, anim);

                    shown = {p.x, p.y};
                });

                registry.each<Player>([&](ecs::Entity e, Player&) {
                    const float target = yawOf(
                        registry.has<Facing>(e) ? registry.get<Facing>(e).dir : Direction::Down);
                    if (!registry.has<Heading>(e)) {
                        registry.add<Heading>(e, target);
                        return;
                    }

                    float& cur = registry.get<Heading>(e).yaw;
                    const float delta = angleDiff(cur, target);
                    const MoveTiming timing =
                        registry.has<MoveTiming>(e) ? registry.get<MoveTiming>(e) : MoveTiming{};
                    const float step = 90.0f * dt / (timing.quarterTurn * kTickSeconds);
                    if (std::fabs(delta) <= step) {
                        cur = target;
                    } else {
                        cur += delta > 0 ? step : -step;
                    }
                    cur = std::fmod(cur + 360.0f, 360.0f);
                });
            }
        

        private:
            static float yawOf(Direction dir) {
                switch (dir) {
                    case Direction::Down:    return 0.0f;
                    case Direction::Right: return 90.0f;
                    case Direction::Up:  return 180.0f;
                    case Direction::Left:  return 270.0f;
                }
                return 0.0f;   // unreachable
            }

            static float angleDiff(float from, float to) {
                float diff = std::fmod(to - from + 540.0f, 360.0f) - 180.0f;
                return diff;
            }
    };
} 