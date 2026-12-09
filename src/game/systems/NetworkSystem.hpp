#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct _ENetHost;
struct _ENetPeer;

namespace game {

    enum class NetRole { Host, Client };

    class NetworkSystem final : public ecs::ISystem {
    public:
        NetworkSystem(NetRole role, const std::string& address = "127.0.0.1",
                    std::uint16_t port = 7777);
        ~NetworkSystem() override;
        NetworkSystem(const NetworkSystem&) = delete;
        NetworkSystem& operator=(const NetworkSystem&) = delete;

        void run(ecs::Registry& registry, float dt) override;

    private:
        void receive(ecs::Registry& registry, const std::uint8_t* data, std::size_t size);
        void sendInput(ecs::Registry& registry);
        void sendSnapshot(ecs::Registry& registry);
        void send(const std::vector<std::uint8_t>& data);
        void sendLevel(ecs::Registry& registry, std::uint8_t type);

        int idle_ = 0;
        NetRole role_;
        _ENetHost* host_ = nullptr;
        _ENetPeer* peer_ = nullptr;
        std::vector<std::uint8_t> last_; 
    };

}