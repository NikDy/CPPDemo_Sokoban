#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/UiComponents.hpp"
#include "render/Origami.hpp"
#include <raylib.h>

namespace game {
    
    class UiSystem final : public ecs::ISystem {
    public:
        void run(ecs::Registry& registry, float) override {
            registry.each<UiClicked>([&](ecs::Entity e, UiClicked&) {
                registry.remove<UiClicked>(e);
            });

            drawBoxes(registry, UiFill::Dim);
            drawBoxes(registry, UiFill::Panel);
            drawBoxes(registry, UiFill::Field);

            registry.each<UiButton, UiRect>([&](ecs::Entity e, UiButton& b, UiRect& r) {
                const Rectangle area = onScreen(r);
                const bool hover = CheckCollisionPointRec(GetMousePosition(), area);
                drawButton(b, area, hover);
                if ((hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                    (b.hotkey != 0 && IsKeyPressed(b.hotkey)))
                    registry.add<UiClicked>(e);
            });

            registry.each<UiLabel, UiRect>([](ecs::Entity, UiLabel& l, UiRect& r) {
                drawLabel(l, onScreen(r));
            });
        }

    private:
        static constexpr int kButtonTextSize = 26;
        static constexpr float kShadowX = 3.0f;
        static constexpr float kShadowY = 4.0f;
        static constexpr float kShadowAlpha = 0.12f;
        static constexpr float kDimAlpha = 0.35f;

        static Rectangle onScreen(const UiRect& r) {
            const bool centered = r.anchor == UiAnchor::Center;
            const float ox = centered ? GetScreenWidth() * 0.5f : 0.0f;
            const float oy = centered ? GetScreenHeight() * 0.5f : 0.0f;
            return {ox + r.x, oy + r.y, r.width, r.height};
        }

        static void drawBoxes(ecs::Registry& registry, UiFill layer) {
            registry.each<UiBox, UiRect>([&](ecs::Entity, UiBox& box, UiRect& r) {
                if (box.fill != layer) return;
                switch (layer) {
                    case UiFill::Dim:   // всегда на весь экран
                        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                                      Fade(BLACK, kDimAlpha));
                        break;
                    case UiFill::Panel: DrawRectangleRec(onScreen(r), origami::kSheet); break;
                    case UiFill::Field: DrawRectangleRec(onScreen(r), origami::kFloorA); break;
                }
            });
        }

        static void drawButton(const UiButton& b, Rectangle r, bool hover) {
            const Color fill = b.selected ? origami::kBox
                             : hover      ? origami::kFloorA
                                          : origami::kFloorB;
            DrawRectangleRec({r.x + kShadowX, r.y + kShadowY, r.width, r.height},
                             Fade(BLACK, kShadowAlpha));
            DrawRectangleRec(r, fill);
            const int width = MeasureText(b.text.c_str(), kButtonTextSize);
            DrawText(b.text.c_str(), int(r.x + (r.width - width) / 2),
                     int(r.y + (r.height - kButtonTextSize) / 2), kButtonTextSize, DARKBROWN);
        }

        static void drawLabel(const UiLabel& l, Rectangle r) {
            const Color color = l.tone == UiTone::Title ? origami::kWall
                              : l.tone == UiTone::Error ? MAROON
                                                        : DARKBROWN;
            const float x = l.centered
                ? r.x + (r.width - MeasureText(l.text.c_str(), l.size)) / 2
                : r.x;
            DrawText(l.text.c_str(), int(x), int(r.y), l.size, color);
        }
    };

}
