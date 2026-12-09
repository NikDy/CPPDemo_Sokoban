#pragma once
#include "ecs/Registry.hpp"
#include "game/components/UiComponents.hpp"
#include <string>

namespace game {
    namespace ui {

        inline ecs::Entity addBox(ecs::Registry& registry, UiRect rect, UiFill fill) {
            const ecs::Entity e = registry.create();
            registry.add<UiRect>(e, rect);
            registry.add<UiBox>(e, fill);
            return e;
        }

        inline ecs::Entity addLabel(ecs::Registry& registry, UiRect rect, const std::string& text,
                                    int size, UiTone tone = UiTone::Text, bool centered = false) {
            const ecs::Entity e = registry.create();
            registry.add<UiRect>(e, rect);
            registry.add<UiLabel>(e, text, size, tone, centered);
            return e;
        }

        inline ecs::Entity addButton(ecs::Registry& registry, UiRect rect, const std::string& text,
                                     UiCommand command, int value = 0,
                                     bool selected = false, int hotkey = 0) {
            const ecs::Entity e = registry.create();
            registry.add<UiRect>(e, rect);
            registry.add<UiButton>(e, text, command, value, selected, hotkey);
            return e;
        }

    }
}
