#include "NetworkSystem.hpp"
#include "../components/Components.hpp"
#include <enet/enet.h>
#include <cctype>
#include <stdexcept>
#include <string>

namespace game {
    namespace {

        enum : std::uint8_t { kInput = 1, kSnapshot = 2, kRestart = 3, kLevel = 5 };

        constexpr std::size_t kEntrySize = 7;
        constexpr std::uint8_t kNoFacing = 255;

        bool validLevelName(const std::string& n) {
            if (n.size() < 5 || n.size() > 64 || n.compare(n.size() - 4, 4, ".txt") != 0)
                return false;
            if (n.find("..") != std::string::npos) return false;
            for (char c : n)
                if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.'))
                    return false;
            return true;
        }

        void put16(std::vector<std::uint8_t>& out, int v) {
            out.push_back(static_cast<std::uint8_t>(v & 0xFF));
            out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
        }
        int get16(const std::uint8_t* p) {
            return static_cast<std::int16_t>(p[0] | (p[1] << 8));
        }

    }

    NetworkSystem::NetworkSystem(NetRole role, const std::string& address,
                                std::uint16_t port)
        : role_(role) {
        if (enet_initialize() != 0) throw std::runtime_error("ENet init failed");

        ENetAddress addr{};
        addr.port = port;
        if (role_ == NetRole::Host) {
            addr.host = ENET_HOST_ANY;
            host_ = enet_host_create(&addr, 1, 1, 0, 0);
        } else {
            host_ = enet_host_create(nullptr, 1, 1, 0, 0);
            if (host_ && enet_address_set_host(&addr, address.c_str()) == 0)
                enet_host_connect(host_, &addr, 1, 0);
        }
        if (!host_) {
            enet_deinitialize();
            throw std::runtime_error("ENet host create failed");
        }
    }

    NetworkSystem::~NetworkSystem() {
        if (peer_) enet_peer_disconnect_now(peer_, 0);
        enet_host_destroy(host_);
        enet_deinitialize();
    }

    void NetworkSystem::run(ecs::Registry& registry, float) {
        ENetEvent event;
        while (enet_host_service(host_, &event, 0) > 0) {
            switch (event.type) {
                case ENET_EVENT_TYPE_CONNECT:
                    peer_ = event.peer;
                    last_.clear();
                    if (role_ == NetRole::Host) sendLevel(registry, kLevel);
                    break;
                case ENET_EVENT_TYPE_RECEIVE:
                    receive(registry, event.packet->data, event.packet->dataLength);
                    enet_packet_destroy(event.packet);
                    break;
                case ENET_EVENT_TYPE_DISCONNECT:
                    peer_ = nullptr;
                    if (role_ == NetRole::Client) 
                        registry.add<NavRequest>(registry.create(), NavAction::Menu);
                    break;
                default:
                    break;
            }
        }

        registry.each<Restarted>([&](ecs::Entity e, Restarted&) {
            sendLevel(registry, kRestart);   
            last_.clear();            
            registry.destroy(e);
        });

        if (role_ == NetRole::Client) sendInput(registry);
        else                          sendSnapshot(registry);
    }

    void NetworkSystem::sendLevel(ecs::Registry& registry, std::uint8_t type) {
        registry.each<CurrentLevel>([&](ecs::Entity, CurrentLevel& l) {
            const std::size_t slash = l.path.find_last_of("/\\");
            const std::string name =
                slash == std::string::npos ? l.path : l.path.substr(slash + 1);
            std::vector<std::uint8_t> data{type, static_cast<std::uint8_t>(name.size())};
            data.insert(data.end(), name.begin(), name.end());
            send(data);
        });
    }

    void NetworkSystem::sendInput(ecs::Registry& registry) {        
        registry.each<MoveIntent>([&](ecs::Entity e, MoveIntent& intent) {
            send({kInput, static_cast<std::uint8_t>(intent.dir)});
            registry.remove<MoveIntent>(e);
        });
    }

    void NetworkSystem::sendSnapshot(ecs::Registry& registry) {
        if (!peer_) return;

        std::vector<std::uint8_t> data{kSnapshot, 0};
        registry.each<NetId, GridPosition>(
            [&](ecs::Entity e, NetId& n, GridPosition& p) {
                put16(data, n.id);
                put16(data, p.x);
                put16(data, p.y);
                data.push_back(registry.has<Facing>(e)
                    ? static_cast<std::uint8_t>(registry.get<Facing>(e).dir)
                    : kNoFacing);
                ++data[1];
            });
        registry.each<SecretExit, Revealed, GridPosition>(
            [&](ecs::Entity, SecretExit&, Revealed&, GridPosition& p) {
                put16(data, p.x);
                put16(data, p.y);
            });

        if (data == last_ && ++idle_ < 30) return;
        idle_ = 0;
        send(data);
        last_ = data;
    }

    void NetworkSystem::receive(ecs::Registry& registry,
                                const std::uint8_t* data, std::size_t size) {
        if (size < 2) return;

        if (role_ == NetRole::Host && data[0] == kInput && size == 2 && data[1] <= 3) {
            const auto dir = static_cast<Direction>(data[1]);
            registry.each<Player>([&](ecs::Entity e, Player& p) {
                if (p.id != 1) return;
                if (registry.has<MoveIntent>(e)) registry.set<MoveIntent>(e, dir);
                else registry.add<MoveIntent>(e, dir);
            });
            return;
        }


        if (role_ == NetRole::Client && (data[0] == kLevel || data[0] == kRestart) &&
            size == 2u + data[1]) {
            const std::string name(reinterpret_cast<const char*>(data + 2), data[1]);
            if (!validLevelName(name)) return;
            const std::string path = "assets/levels/" + name;

            bool same = false;
            registry.each<CurrentLevel>([&](ecs::Entity, CurrentLevel& l) { same = l.path == path; });
            if (data[0] == kRestart || !same)
                registry.add<RestartRequest>(registry.create(), path);
            return;
        }

        if (role_ != NetRole::Client || data[0] != kSnapshot) return;

        const std::size_t end = 2 + data[1] * kEntrySize;
        if (size != end && size != end + 4) return;

        for (std::size_t i = 2; i < end; i += kEntrySize) {
            const int id = get16(data + i);
            const std::uint8_t facing = data[i + 6];
            registry.each<NetId, GridPosition>(
                [&](ecs::Entity e, NetId& n, GridPosition& p) {
                    if (n.id != id) return;
                    p.x = get16(data + i + 2);
                    p.y = get16(data + i + 4);
                    if (facing <= 3) registry.set<Facing>(e, static_cast<Direction>(facing));
                });
        }

        if (size == end + 4) {
            bool exists = false;
            registry.each<SecretExit>([&](ecs::Entity, SecretExit&) { exists = true; });
            if (!exists) {
                const auto e = registry.create();
                registry.add<GridPosition>(e, get16(data + end), get16(data + end + 2));
                registry.add<SecretExit>(e);
                registry.add<Revealed>(e);
            }
        }
    }

    void NetworkSystem::send(const std::vector<std::uint8_t>& data) {
        if (!peer_) return;
        ENetPacket* packet =
            enet_packet_create(data.data(), data.size(), ENET_PACKET_FLAG_RELIABLE);
        if (packet && enet_peer_send(peer_, 0, packet) < 0) enet_packet_destroy(packet);
    }

}