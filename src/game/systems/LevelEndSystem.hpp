#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include "../level/LevelList.hpp"
#include "../ui/Widgets.hpp"
#include <raylib.h>
#include <string>

namespace game {
    
    class LevelEndSystem final : public ecs::ISystem {
    public:
        explicit LevelEndSystem(bool isHost) : isHost_(isHost) {}

        void run(ecs::Registry& registry, float) override {
            if (!registry.any<Completed>()) {
                registry.each<LevelEndWidget>([&](ecs::Entity e, LevelEndWidget&) {
                    registry.destroy(e);
                });
                return;
            }
            if (!registry.any<LevelEndWidget>()) show(registry);

            registry.each<LevelEndWidget, UiButton, UiClicked>(
                [&](ecs::Entity, LevelEndWidget&, UiButton& b, UiClicked&) {
                    apply(registry, b.command);
                });
        }

    private:
        static std::string nextPath(ecs::Registry& registry) {
            std::string next;
            registry.each<CurrentLevel>([&](ecs::Entity, CurrentLevel& l) {
                next = nextLevelPath(l.path);
            });
            return next;
        }

        static UiRect row(float y, float width, float height) {
            return {UiAnchor::Center, -width * 0.5f, y, width, height};
        }

        void show(ecs::Registry& registry) const {
            const auto own = [&](ecs::Entity e) { registry.add<LevelEndWidget>(e); };
            const float w = 480.0f, buttonW = 360.0f, buttonH = 56.0f;

            own(ui::addBox(registry, row(0, 0, 0), UiFill::Dim));
            own(ui::addBox(registry, row(-150.0f, w, 330.0f), UiFill::Panel));
            own(ui::addLabel(registry, row(-120.0f, w, 0), "Level complete!", 40,
                             UiTone::Text, true));

            if (isHost_) {
                if (!nextPath(registry).empty())
                    own(ui::addButton(registry, row(-40.0f, buttonW, buttonH), "Next level",
                                      UiCommand::NextLevel, 0, false, KEY_ENTER));
                own(ui::addButton(registry, row(36.0f, buttonW, buttonH), "Restart",
                                  UiCommand::Restart));
            } else {
                own(ui::addLabel(registry, row(-20.0f, w, 0), "Waiting for host...", 26,
                                 UiTone::Text, true));
            }
            own(ui::addButton(registry, row(112.0f, buttonW, buttonH), "Menu",
                              UiCommand::Menu, 0, false, KEY_ESCAPE));
        }

        static void apply(ecs::Registry& registry, UiCommand command) {
            if (command == UiCommand::NextLevel) {
                const std::string next = nextPath(registry);
                if (!next.empty()) registry.add<RestartRequest>(registry.create(), next);
            } else if (command == UiCommand::Restart) {
                registry.add<RestartRequest>(registry.create());
            } else if (command == UiCommand::Menu) {
                registry.add<NavRequest>(registry.create(), NavAction::Menu);
            }
        }

        bool isHost_;
    };

}
