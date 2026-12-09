#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include "../level/LevelLoader.hpp"
#include <string>

namespace game {

    class RestartSystem final : public ecs::ISystem {
    public:
        explicit RestartSystem(bool isHost) : isHost_(isHost) {}

        void run(ecs::Registry& registry, float) override {
            bool requested = false;
            std::string path;
            registry.each<RestartRequest>([&](ecs::Entity e, RestartRequest& r) {
                requested = true;
                if (!r.path.empty()) path = r.path;
                registry.destroy(e);
            });
            if (!requested) return;

            if (path.empty())
                registry.each<CurrentLevel>([&](ecs::Entity, CurrentLevel& l) { path = l.path; });
            if (path.empty()) return;   // уровень ещё не загружен

            // у всех объектов уровня (стены, ящики, фигурки, выход) есть GridPosition
            registry.each<GridPosition>([&](ecs::Entity e, GridPosition&) {
                registry.destroy(e);
            });

            loadLevel(registry, path, isHost_);

            if (isHost_) registry.add<Restarted>(registry.create());   // для сети
        }

    private:
        bool isHost_;
    };

}
