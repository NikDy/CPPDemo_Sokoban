#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include "../ui/Widgets.hpp"

namespace game {

    class WaitingScreenSystem final : public ecs::ISystem {
    public:
        void run(ecs::Registry& registry, float) override {
            if (registry.any<CurrentLevel>()) {
                registry.each<WaitingWidget>([&](ecs::Entity e, WaitingWidget&) {
                    registry.destroy(e);
                });
            } else if (!registry.any<WaitingWidget>()) {
                const ecs::Entity e = ui::addLabel(
                    registry, {UiAnchor::TopLeft, 20.0f, 20.0f, 0, 0}, "Waiting for host...", 30);
                registry.add<WaitingWidget>(e);
            }
        }
    };

}
