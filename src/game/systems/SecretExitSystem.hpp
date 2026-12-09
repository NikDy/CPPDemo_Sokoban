#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"

namespace game {

    class SecretExitSystem final : public ecs::ISystem {
    public:
        void run(ecs::Registry& registry, float) override {
            registry.each<SecretExit, GridPosition>(
                [&](ecs::Entity e, SecretExit&, GridPosition& pos) {
                    if (!registry.has<Revealed>(e)) {
                        if (occupied<Box>(registry, pos)) return;
                        registry.add<Revealed>(e);
                    }
                    if (!registry.has<Completed>(e) && occupied<Player>(registry, pos))
                        registry.add<Completed>(e);
                });
        }

    private:
        template <class Tag>
        static bool occupied(ecs::Registry& registry, GridPosition at) {
            bool found = false;
            registry.each<Tag, GridPosition>([&](ecs::Entity, Tag&, GridPosition& p) {
                if (p.x == at.x && p.y == at.y) found = true;
            });
            return found;
        }
    };

}