#pragma once
#include <cassert>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>
#include <stdexcept>

namespace ecs {

    struct Entity {
        std::uint32_t index = 0;
        std::uint32_t generation = 0; 
    };

    inline bool operator==(const Entity& a, const Entity& b) {
        return a.index == b.index && a.generation == b.generation;
    }
    inline bool operator!=(const Entity& a, const Entity& b) { return !(a == b); }

    namespace detail {

        inline std::size_t nextTypeId() { static std::size_t id = 0; return id++; }

        template <class T>
        std::size_t typeId() { static const std::size_t id = nextTypeId(); return id; }

        inline bool allTrue(std::initializer_list<bool> values) {
            for (bool v : values)
                if (!v) return false;
            return true;
        }

        class IPool {
        public:
            virtual ~IPool() = default;
            virtual void remove(std::uint32_t index) = 0;
        };

        template <class T>
        class ComponentPool final : public IPool {
        public:
            bool has(std::uint32_t i) const { return i < sparse_.size() && sparse_[i] != none(); }

            T& get(std::uint32_t i) { assert(has(i)); return data_[sparse_[i]]; }

            template <class... Args>
            T& add(Entity e, Args&&... args) {
                assert(!has(e.index));
                if (e.index >= sparse_.size()) sparse_.resize(e.index + 1, none());
                data_.push_back(T{std::forward<Args>(args)...});
                owners_.push_back(e);
                sparse_[e.index] = data_.size() - 1;
                return data_.back();
            }


            void remove(std::uint32_t i) override {   // swap-and-pop
                if (!has(i)) return;
                const std::size_t pos = sparse_[i];
                data_[pos] = std::move(data_.back());
                owners_[pos] = owners_.back();
                sparse_[owners_[pos].index] = pos;
                sparse_[i] = none();
                data_.pop_back();
                owners_.pop_back();
            }

            const std::vector<Entity>& owners() const { return owners_; }

        private:
            static std::size_t none() { return static_cast<std::size_t>(-1); }

            std::vector<std::size_t> sparse_;   // index сущности -> позиция в data_
            std::vector<Entity> owners_;        // позиция -> сущность
            std::vector<T> data_;               // компоненты лежат плотно
        };

    }

    class Registry {
    public:
        Entity create() {
            if (!free_.empty()) {
                const std::uint32_t i = free_.back();
                free_.pop_back();
                return {i, generations_[i]};
            }
            generations_.push_back(0);
            return {static_cast<std::uint32_t>(generations_.size() - 1), 0};
        }

        bool alive(Entity e) const {
            return e.index < generations_.size() && generations_[e.index] == e.generation;
        }

        void destroy(Entity e) {
            if (!alive(e)) return;
            for (auto& p : pools_)
                if (p) p->remove(e.index);
            ++generations_[e.index];
            free_.push_back(e.index);
        }

        template <class T, class... Args>
        T& add(Entity e, Args&&... args) {
            if (!alive(e) || has<T>(e)) throw std::logic_error("Registry::add: bad entity");
            return assure<T>().add(e, std::forward<Args>(args)...);
        }

        template <class T, class... Args>
        T& set(Entity e, Args&&... args) {
            if (has<T>(e)) return get<T>(e) = T{std::forward<Args>(args)...};
            return add<T>(e, std::forward<Args>(args)...);
        }

        template <class T>
        bool has(Entity e) const {
            const auto* p = find<T>();
            return alive(e) && p && p->has(e.index);
        }

        template <class T>
        T& get(Entity e) {
            if (!has<T>(e)) throw std::logic_error("Registry::get: no component");
            return find<T>()->get(e.index);
        }

        template <class T>
        void remove(Entity e) {
            if (has<T>(e)) find<T>()->remove(e.index);
        }

        template <class T>
        bool any() const {
            const auto* p = find<T>();
            return p && !p->owners().empty();
        }

        template <class First, class... Rest, class Fn>
        void each(Fn&& fn) {
            auto* pool = find<First>();
            if (!pool) return;
            const auto& owners = pool->owners();
            for (std::size_t n = owners.size(); n-- > 0;) {
                const Entity e = owners[n];
                if (detail::allTrue({true, has<Rest>(e)...})) fn(e, get<First>(e), get<Rest>(e)...);
            }
        }

    private:
        template <class T>
        detail::ComponentPool<T>* find() const {
            const auto id = detail::typeId<T>();
            if (id >= pools_.size()) return nullptr;
            return static_cast<detail::ComponentPool<T>*>(pools_[id].get());
        }

        template <class T>
        detail::ComponentPool<T>& assure() {
            const auto id = detail::typeId<T>();
            if (id >= pools_.size()) pools_.resize(id + 1);
            if (!pools_[id]) pools_[id] = std::make_unique<detail::ComponentPool<T>>();
            return *find<T>();
        }

        std::vector<std::unique_ptr<detail::IPool>> pools_;
        std::vector<std::uint32_t> generations_;
        std::vector<std::uint32_t> free_;
    };

}