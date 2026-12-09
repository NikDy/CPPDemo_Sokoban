#include "menu.hpp"
#include "game/systems/UiSystem.hpp"
#include "game/ui/Widgets.hpp"
#include "render/Origami.hpp"
#include <raylib.h>
#include <algorithm>
#include <string>
#include <vector>

namespace {

    using game::UiCommand;
    using game::UiFill;
    using game::UiRect;
    using game::UiTone;

    constexpr std::size_t kMaxShownLevels = 8;

    struct MenuState {
        bool host;
        std::string address;
        int level;
    };

    std::vector<std::string> findLevels() {
        std::vector<std::string> levels;
        FilePathList files = LoadDirectoryFilesEx("assets/levels", ".txt", false);
        for (unsigned i = 0; i < files.count; ++i)
            levels.push_back(GetFileName(files.paths[i]));
        UnloadDirectoryFiles(files);
        std::sort(levels.begin(), levels.end());
        return levels;
    }

    void editAddress(std::string& text) {
        for (int c = GetCharPressed(); c > 0; c = GetCharPressed())
            if (((c >= '0' && c <= '9') || c == '.') && text.size() < 15)
                text.push_back(static_cast<char>(c));
        if (IsKeyPressed(KEY_BACKSPACE) && !text.empty()) text.pop_back();
    }

    UiRect at(float x, float y, float width = 0, float height = 0) {
        return {game::UiAnchor::TopLeft, x, y, width, height};
    }

    void build(ecs::Registry& registry, const MenuState& state,
               const std::vector<std::string>& levels) {
        using namespace game::ui;

        addLabel(registry, at(80, 60), "ORIGAMI SOKOBAN", 56, UiTone::Title);
        addLabel(registry, at(80, 140), "Mode", 24);
        addButton(registry, at(80, 175, 200, 56), "Host", UiCommand::ChooseHost, 0, state.host);
        addButton(registry, at(300, 175, 200, 56), "Join", UiCommand::ChooseJoin, 0, !state.host);

        if (state.host) {
            addLabel(registry, at(700, 140), "Level", 24);
            if (levels.empty())
                addLabel(registry, at(700, 180), "assets/levels is empty", 24, UiTone::Error);
            for (std::size_t i = 0; i < levels.size() && i < kMaxShownLevels; ++i)
                addButton(registry, at(700, 175.0f + i * 64.0f, 420, 52), levels[i],
                          UiCommand::SelectLevel, int(i), int(i) == state.level);
        } else {
            addLabel(registry, at(80, 260), "Host IP", 24);
            addBox(registry, at(80, 295, 420, 52), UiFill::Field);
            addLabel(registry, at(94, 308), state.address, 28);
        }

        const bool canStart = state.host ? !levels.empty() : !state.address.empty();
        if (canStart)
            addButton(registry, at(80, 540, 420, 72),
                      state.host ? "Start (wait for player)" : "Connect", UiCommand::Start);
    }

}

bool runMenu(LaunchOptions& options) {
    const std::vector<std::string> levels = findLevels();
    MenuState state{options.role == game::NetRole::Host, options.address, 0};
    ecs::Registry registry;
    game::UiSystem ui;

    while (!WindowShouldClose()) {
        if (!state.host) editAddress(state.address);
        build(registry, state, levels);

        BeginDrawing();
        ClearBackground(origami::kBackground);
        ui.run(registry, 0.0f);
        EndDrawing();

        bool start = false;
        registry.each<game::UiButton, game::UiClicked>(
            [&](ecs::Entity, game::UiButton& b, game::UiClicked&) {
                switch (b.command) {
                    case UiCommand::ChooseHost:  state.host = true; break;
                    case UiCommand::ChooseJoin:  state.host = false; break;
                    case UiCommand::SelectLevel: state.level = b.value; break;
                    case UiCommand::Start:       start = true; break;
                    default: break;
                }
            });
        // меню маленькое, поэтому виджеты строятся заново каждый кадр
        registry.each<game::UiRect>([&](ecs::Entity e, game::UiRect&) { registry.destroy(e); });

        if (start) {
            options.role = state.host ? game::NetRole::Host : game::NetRole::Client;
            options.address = state.address;
            if (state.host) options.levelPath = "assets/levels/" + levels[state.level];
            return true;
        }
    }
    return false;
}
