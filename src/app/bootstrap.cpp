#include "bootstrap.hpp"
#include "gameloop.hpp"
#include "ecs/Registry.hpp"
#include "ecs/SystemScheduler.hpp"
#include "game/systems/InputSystem.hpp"
#include "game/systems/NetworkSystem.hpp"
#include "game/systems/MovementSystem.hpp"
#include "game/systems/SecretExitSystem.hpp"
#include "game/systems/RenderSystem.hpp"
#include "game/level/LevelLoader.hpp"
#include "game/systems/AnimationSystem.hpp"
#include "game/systems/LevelEndSystem.hpp"
#include "game/systems/UiSystem.hpp"
#include "game/systems/WaitingScreenSystem.hpp"
#include "game/systems/RestartSystem.hpp"
#include "game/components/Components.hpp"
#include "game/systems/LockSystem.hpp"
#include "menu.hpp"
#include <iostream>
#include <exception>
#include <vector>
#include <algorithm>


#include <raylib.h>

namespace {
    struct Window {
        Window()  
        { 
            SetConfigFlags(FLAG_MSAA_4X_HINT);
            InitWindow(1280, 720, "Origami Sokoban");
            SetExitKey(KEY_NULL);   // ESC не закрывает окно, им пользуется панель конца уровня
            SetTargetFPS(144); 
        }
        ~Window() { CloseWindow(); }
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
    };

    bool runGame(const LaunchOptions& options, game::NavAction& action)
    {
        const bool isHost = options.role == game::NetRole::Host;
        SetWindowTitle(isHost ? "Origami Sokoban - Host" : "Origami Sokoban - Client");

        ecs::Registry registry;
        ecs::SystemScheduler scheduler;

        if (isHost) game::loadLevel(registry, options.levelPath, true);

        scheduler.add<game::InputSystem>(ecs::RunPhase::Input, std::uint8_t(isHost ? 0 : 1));
        scheduler.add<game::RestartSystem>(ecs::RunPhase::Fixed, isHost);
        scheduler.add<game::NetworkSystem>(ecs::RunPhase::Fixed, options.role,
                                        options.address, options.port);
        scheduler.add<game::LockSystem>(ecs::RunPhase::Fixed);
        scheduler.add<game::MovementSystem>(ecs::RunPhase::Fixed);
        scheduler.add<game::SecretExitSystem>(ecs::RunPhase::Fixed);
        scheduler.add<game::AnimationSystem>(ecs::RunPhase::Render);
        scheduler.add<game::RenderSystem>(ecs::RunPhase::Render);
        scheduler.add<game::WaitingScreenSystem>(ecs::RunPhase::Render);
        scheduler.add<game::LevelEndSystem>(ecs::RunPhase::Render, isHost);
        scheduler.add<game::UiSystem>(ecs::RunPhase::Render);

        return runGameLoop(scheduler, registry, action);
    }
}

int bootstrap(const LaunchOptions& start)
{
    Window window;
    ChangeDirectory(GetApplicationDirectory());

    LaunchOptions options = start;
    bool inMenu = start.showMenu;
    while (true) {
        if (inMenu && !runMenu(options)) break;

        game::NavAction action = game::NavAction::Menu;
        bool requested = false;
        try {
            requested = runGame(options, action);
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << '\n'; 
            action = game::NavAction::Menu;
            requested = true;
        }
        if (!requested || WindowShouldClose()) break;

        inMenu = true;   
    }
    return 0;
}
