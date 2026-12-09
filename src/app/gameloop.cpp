#include "gameloop.hpp"
#include <raylib.h>
#include <algorithm>

bool runGameLoop(ecs::SystemScheduler& scheduler, ecs::Registry& registry, game::NavAction& action)
{
    constexpr float kFixedDt  = game::kTickSeconds;
    constexpr float kMaxFrame = 0.25f;
    float accumulator = 0.0f;

    while (!WindowShouldClose())
    {
        const float frame = std::min(GetFrameTime(), kMaxFrame);
        accumulator += frame;

        scheduler.run(ecs::RunPhase::Input, registry, frame);

        for (; accumulator >= kFixedDt; accumulator -= kFixedDt)
            scheduler.run(ecs::RunPhase::Fixed, registry, kFixedDt);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        scheduler.run(ecs::RunPhase::Render, registry, frame);
        EndDrawing();
        bool requested = false;
        registry.each<game::NavRequest>([&](ecs::Entity, game::NavRequest& r) {
            action = r.action;
            requested = true;
        });
        if (requested) return true;
    }
    return false;
}