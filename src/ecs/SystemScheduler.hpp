#pragma once
#include "System.hpp"
#include <array>
#include <memory>
#include <utility>
#include <vector>

namespace ecs {

class SystemScheduler {
    public:
        template <class T, class... Args>
        void add(RunPhase phase, Args&&... args) {
            slot(phase).push_back(std::make_unique<T>(std::forward<Args>(args)...));
        }

        void run(RunPhase phase, Registry& registry, float dt) {
            for (auto& system : slot(phase)) system->run(registry, dt);
        }

    private:
        using Systems = std::vector<std::unique_ptr<ISystem>>;

        Systems& slot(RunPhase p) { return phases_[static_cast<std::size_t>(p)]; }

        std::array<Systems, static_cast<std::size_t>(RunPhase::Count)> phases_;
    };

}