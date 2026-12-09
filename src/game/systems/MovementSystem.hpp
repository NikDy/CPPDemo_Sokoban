#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include "LockSystem.hpp"

namespace game {

    class MovementSystem final : public ecs::ISystem {
    public:
        void run(ecs::Registry& registry, float) override {
            registry.each<MoveIntent, Player, GridPosition>(
                [&](ecs::Entity e, MoveIntent& intent, Player&, GridPosition& pos) {
                    if (registry.has<Lock>(e)) return;

                    const Direction want = intent.dir;
                    const Direction have = facingOf(registry, e);
                    if (have != want) {
                        registry.set<Facing>(e, want);
                        const int quarters = opposite(have, want) ? 2 : 1;
                        lock(registry, e, quarters * timingOf(registry, e).quarterTurn);
                        return;
                    }
                    registry.remove<MoveIntent>(e);   
                    tryMove(registry, e, pos, want);  
                });
        }

    private:
        static GridPosition step(GridPosition p, Direction d) {
            switch (d) {
                case Direction::Up:    --p.y; break;
                case Direction::Down:  ++p.y; break;
                case Direction::Left:  --p.x; break;
                case Direction::Right: ++p.x; break;
            }
            return p;
        }

        template <class Tag>
        static bool findAt(ecs::Registry& registry, GridPosition at, ecs::Entity& out) {
            bool found = false;
            registry.each<Tag, GridPosition>([&](ecs::Entity e, Tag&, GridPosition& p) {
                if (p.x == at.x && p.y == at.y) { out = e; found = true; }
            });
            return found;
        }

        static bool isBlocked(ecs::Registry& registry, GridPosition at) {
            ecs::Entity unused;
            return findAt<Wall>(registry, at, unused)
                || findAt<Box>(registry, at, unused)
                || findAt<Player>(registry, at, unused);
        }

        static void tryMove(ecs::Registry& registry, ecs::Entity e,
                            GridPosition& pos, Direction dir) {
            const GridPosition target = step(pos, dir);

            ecs::Entity other;
            if (findAt<Wall>(registry, target, other)) return;
            if (findAt<Player>(registry, target, other)) return;
                            
            if (findAt<Box>(registry, target, other)) {
                if (registry.has<Lock>(other)) return;   // ящик ещё в движении
                const GridPosition beyond = step(target, dir);
                if (isBlocked(registry, beyond)) return;
                moveTo(registry, other, registry.get<GridPosition>(other), beyond);
            }

            moveTo(registry, e, pos, target);
        }

        static void moveTo(ecs::Registry& registry, ecs::Entity e,
                   GridPosition& pos, GridPosition to) {
            lock(registry, e, timingOf(registry, e).step);
            pos = to;
        }

        static Direction facingOf(ecs::Registry& registry, ecs::Entity e) {
            return registry.has<Facing>(e) ? registry.get<Facing>(e).dir : Direction::Down;
        }

        static bool opposite(Direction a, Direction b) {   // Up/Down и Left/Right
            return (static_cast<int>(a) ^ static_cast<int>(b)) == 1;
        }

        static MoveTiming timingOf(ecs::Registry& registry, ecs::Entity e) {
            return registry.has<MoveTiming>(e) ? registry.get<MoveTiming>(e) : MoveTiming{};
        }
    };

}