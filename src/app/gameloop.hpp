#pragma once
#include "ecs/Registry.hpp"
#include "ecs/SystemScheduler.hpp"
#include "game/components/Components.hpp"

bool runGameLoop(ecs::SystemScheduler& scheduler, ecs::Registry& registry,
                 game::NavAction& action);

