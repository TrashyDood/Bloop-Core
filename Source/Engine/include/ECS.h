#pragma once

#include "Shared.h"
#include "Engine.h"
#include "TemplateUtils.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>
#include <functional>
#include <stack>
#include <type_traits>
#include <type_traits>

namespace Engine
{
    template <typename T>
    using List = std::vector<T>;
    template <typename T>
    using SparseList = std::vector<T>;

    using Index = std::size_t;
    using Generation = UInt32;

    inline constexpr Index INVALID_INDEX = std::numeric_limits<Index>::max();
    inline constexpr Generation INVALID_GENERATION = std::numeric_limits<Generation>::max();

    // A container for a single component type, which stores instances of the component and the entities they belong to.
    template <typename TComponent>
    class ComponentPool
    {
        List<TComponent> instances{}; // Instances of the component type.
        List<Index> entities{}; // The entities that own the component instances.
        SparseList<Index> lookUp{}; // Maps entity IDs to component instance indices.

    public:
        auto Instances() { return RangeView(instances.begin(), instances.end()); }
        auto Instances() const { return RangeView(instances.begin(), instances.end()); }
        auto Entities() const { return RangeView(entities.begin(), entities.end()); }

        bool HasEntity(const Index entityIndex) const noexcept{ return entityIndex < lookUp.size() && lookUp[entityIndex] != INVALID_INDEX; }

        Index GetEntity(const Index componentIndex) { return entities[componentIndex]; }
        Index GetEntity(const Index componentIndex) const { return entities[componentIndex]; }

        TComponent *GetInstance(const Index entityIndex) noexcept
        { 
            return HasEntity(entityIndex) ? &instances[lookUp[entityIndex]] : nullptr;
        }

        const TComponent *GetInstance(const Index entityIndex) const noexcept
        {
            return HasEntity(entityIndex) ? &instances[lookUp[entityIndex]] : nullptr;
        }

        void SetInstance(const Index entityIndex, TComponent &&newInstance)
        {
            if (HasEntity(entityIndex))
            {
                instances[lookUp[entityIndex]] = std::move(newInstance);
                return;
            }

            if (entityIndex >= lookUp.size())
                lookUp.resize(entityIndex + 1, INVALID_INDEX);

            lookUp[entityIndex] = instances.size();
            instances.push_back(std::move(newInstance));
            entities.emplace_back(entityIndex);
            return;
        }

        bool RemoveInstance(Index entityIndex)
        {
            if (!HasEntity(entityIndex))
                return false;

            const auto componentIndex = lookUp[entityIndex];
            const auto lastComponentId = instances.size() - 1;

            if (componentIndex != lastComponentId)
            {
                const auto lastEntityIndex = entities[lastComponentId];
                instances[componentIndex] = std::move(instances[lastComponentId]);
                entities[componentIndex] = lastEntityIndex;
                lookUp[lastEntityIndex] = componentIndex;
            }

            instances.pop_back();
            entities.pop_back();
            lookUp[entityIndex] = INVALID_INDEX;
            return true;
        }
    };

    template <typename... TComponents>
    struct ComponentPools : ComponentPool<TComponents>...
    {
        template <typename TComponent>
        static constexpr bool ValidComponent = IsAnyOf<std::decay_t<TComponent>, TComponents...>;

        template <typename... TComps>
        static constexpr bool ValidComponents = (ValidComponent<TComps> && ...) &&
            AreUniqueTypes<std::decay_t<TComps>...>::value;

        template <typename T>
        using RequireComponent = std::enable_if_t<ValidComponent<T>>;
        template <typename... T>
        using RequireComponents = std::enable_if_t<ValidComponents<T...>>;

        template <typename TComponent, typename = RequireComponent<TComponent>>
        auto &Pool() { return static_cast<ComponentPool<std::decay_t<TComponent>> &>(*this); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        const auto &Pool() const { return static_cast<const ComponentPool<std::decay_t<TComponent>> &>(*this); }
    };

    struct EntityHandle { const Index index; const Generation generation; };

    class EntityPool
    {
        struct Slot { Generation generation = 0; bool alive = false; };

        std::vector<Slot> slots;
        std::stack<Index, std::vector<Index>> freeIndices;
        Index aliveCount = 0;

    public:
        [[nodiscard]] Index SlotCount() const noexcept { return slots.size(); }
        [[nodiscard]] Index EntityCount() const noexcept { return aliveCount; }

        [[nodiscard]] bool IsValidEntity(const EntityHandle &entity) const noexcept
        {
            return entity.index < slots.size() &&
                slots[entity.index].alive &&
                slots[entity.index].generation == entity.generation;
        }

        [[nodiscard]] EntityHandle GetHandle(const Index index) const noexcept
        {
            return index < slots.size() && slots[index].alive
                ? EntityHandle{index, slots[index].generation}
                : EntityHandle{INVALID_INDEX, INVALID_GENERATION};
        }

        EntityHandle Create( )
        {
            Index index;
            if (freeIndices.empty())
            {
                index = slots.size();
                slots.emplace_back();
            }
            else
            {
                index = freeIndices.top();
                freeIndices.pop();
            }

            Slot &slot = slots[index];
            slot.alive = true;
            ++aliveCount;
            return {index, slot.generation};
        }

        bool Destroy(const EntityHandle &entity)
        {
            if (!IsValidEntity(entity))
                return false;

            Slot &slot = slots[entity.index];
            slot.alive = false;
            --aliveCount;

            if (slot.generation < INVALID_GENERATION)
            {
                ++slot.generation;
                freeIndices.push(entity.index);
            }
            return true;
        }
    };

    template <typename... TComponents>
    class EntityManager
    {
        ComponentPools<TComponents...> componentPools;
        EntityPool entityPool;

        template <typename... T>
        using RequireComponents = typename ComponentPools<TComponents...>::template RequireComponents<T...>;
        template <typename T>
        using RequireComponent = typename ComponentPools<TComponents...>::template RequireComponent<T>;

        template <typename TComponent, typename = RequireComponent<TComponent>>
        auto &CompPool() { return componentPools.template Pool<TComponent>(); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        const auto &CompPool() const { return componentPools.template Pool<TComponent>(); }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        void SetComponent(const EntityHandle &entity, TComponent &&newComponent)
        {
            if constexpr (std::is_lvalue_reference_v<TComponent>)
                return CompPool<TComponent>().SetInstance(
                    entity.index, std::decay_t<TComponent>(newComponent)); // Copy the value if it's an lvalue reference
            else
                return CompPool<TComponent>().SetInstance(
                    entity.index, std::forward<TComponent>(newComponent)); // Move the value if it's an rvalue reference
        }

        template <typename... TComps, typename = RequireComponents<TComps...>>
        void SetComponents(const EntityHandle &entity, TComps &&... newComponents)
        {
            (SetComponent(entity, std::forward<TComps>(newComponents)), ...);
        }

    public:
        static constexpr Index ComponentCount = sizeof...(TComponents);

        [[nodiscard]] std::size_t EntityCount() const noexcept { return entityPool.EntityCount(); }
        [[nodiscard]] bool IsValidEntity(const EntityHandle &entity) const noexcept { return entityPool.IsValidEntity(entity); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] Index InstanceCount() const noexcept { return CompPool<TComponent>().instances.size(); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Instances() { return CompPool<TComponent>().Instances(); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Instances() const { return CompPool<TComponent>().Instances(); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Entities() const { return CompPool<TComponent>().Entities(); }
        [[nodiscard]] EntityHandle GetHandle(const Index index) const noexcept { return entityPool.GetHandle(index); }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] bool HasComponent(const EntityHandle &entity) const noexcept
        {
            return IsValidEntity(entity) &&
                CompPool<TComponent>().HasEntity(entity.index);
        }

        template <typename... TComps, typename = RequireComponents<TComps...>>
        bool GetComponents(const EntityHandle &entity, TComps *&... outComponents) noexcept
        {
            if (!IsValidEntity(entity))
            {
                ((outComponents = nullptr), ...);
                return false;
            }

            ((outComponents = CompPool<TComps>().GetInstance(entity.index)), ...);
            return ((outComponents != nullptr) && ...);
        }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        bool AddComponent(const EntityHandle &entity, TComponent &&newComponent, const bool overwriteExisting = false)
        {
            if (!HasComponent<TComponent>(entity) || overwriteExisting)
                SetComponent(entity, std::forward<TComponent>(newComponent));

            return false;
        }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        bool RemoveComponent(const EntityHandle &entity)
        {
            if (HasComponent<TComponent>(entity))
                return CompPool<TComponent>().RemoveInstance(entity.index);

            return false;
        }

        template <typename... TComps, typename = RequireComponents<TComps...>>
        EntityHandle Create(TComps &&... initialComponents)
        {
            const EntityHandle entity = entityPool.Create();
            SetComponents(entity, std::forward<TComps>(initialComponents)...);
            return entity;
        }

        bool Destroy(const EntityHandle &entity)
        {
            if (!entityPool.Destroy(entity))
                return false;

            (CompPool<TComponents>().RemoveInstance(entity.index), ...);
            return true;
        }
    };
}
