#pragma once

namespace ecs {

class Registry;

enum class RunPhase { Input, Fixed, Render, Count };

    class ISystem {
    public:
        virtual ~ISystem() = default;
        virtual void run(Registry& registry, float dt) = 0;
    };

}