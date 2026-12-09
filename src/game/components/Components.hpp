#pragma once
#include <cstdint>
#include <string>

namespace game {

    constexpr float kTickSeconds = 1.0f / 60.0f;   // 60 ticks per second

    // --- positioning ---
    struct GridPosition { int x; int y; };

    enum class Direction : std::uint8_t { Up, Down, Left, Right };

    // --- entities ---
    struct Player { std::uint8_t id; };   // 0 is the host, others is the client
    struct Box {};                        // can be pushed by the player
    struct Wall {};                       // cannot be passed through


    // --- network details ---
    struct NetId { std::uint16_t id; };   // same for host and client, 0 is reserved for the host
    struct Completed {};                  // player has reached the exit (host and client can see it)
    struct Restarted {};                      // event: level reset, notify client

    // --- secret exits ---
    struct SecretExit {};                 // exit position is hidden by a box
    struct Revealed {};                   // can be seen by the player (box is pushed away)

    // --- intents ---
    struct MoveIntent { Direction dir; }; // player wants to move in a direction, host and client can see it
    struct RestartRequest { std::string path; };   // request to restart the level or load a new one, host and client can see it
    struct CurrentLevel { std::string path; int width; int height; };   // current level info, host and client must agree on it
    struct Lock {int ticks;};   // entity is locked for a number of ticks, cannot move or be moved

    // --- rendering details ---
    struct MoveTiming { int step = 8; int quarterTurn = 5; }; // number of ticks for a single step and a quarter turn, used for animation speed
    struct Facing { Direction dir; }; // direction the entity is facing, used for rendering and network synchronization
    struct Heading { float yaw; };   // current visual yaw of the entity, 0..360 degrees, 0 is facing down
    struct MoveAnimation { // animation of an entity moving from one grid position to another
        int fromX;
        int fromY;
        float progress;                   // 0..1
        float seconds;
    };
    struct ShownPosition { int x; int y; };   // позиция, которую анимация видела последней

    enum class NavAction { Menu };
    struct NavRequest { // request to navigate to a different screen, host and client can see it
        NavAction action; 
    };

}