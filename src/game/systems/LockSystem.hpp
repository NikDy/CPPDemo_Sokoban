#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include <algorithm>

namespace game {
    inline void lock(ecs::Registry& registry, ecs::Entity e, int ticks) {
        if (ticks <= 0) return;
        if (registry.has<Lock>(e)) {
            int& left = registry.get<Lock>(e).ticks;
            left = std::max(left, ticks);
        } else {
            registry.add<Lock>(e, ticks);
        }
    }

    class LockSystem final : public ecs::ISystem {
    public:
        void run(ecs::Registry& registry, float) override {
            registry.each<Lock>([&](ecs::Entity e, Lock& l) {
                if (--l.ticks <= 0) registry.remove<Lock>(e);
            });
        }
    };
}