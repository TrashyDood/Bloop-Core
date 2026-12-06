#pragma once

#include "Shared.h"
#include "Engine.h"
#include "TemplateUtils.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>
#include <functional>
#include <queue>

#define INVALID_INDEX std::numeric_limits<std::size_t>::max()

namespace Engine
{
    using EntityId = std::size_t;
    using ComponentId = std::size_t;

    template <typename T>
    using List = std::vector<T>;
    template <typename T>
    using SparseList = std::vector<T>;

    // A container for a single component type, which stores instances of the component and the entities they belong to.
    template <typename TComponent>
    struct ComponentContainer
    {
        List<TComponent> instances{}; // Instances of the component type.
        List<EntityId> entities{}; // The entities that own the component instances.
        SparseList<ComponentId> lookUp{}; // Maps entity IDs to component instance indices.

        auto Instances() { return RangeView(instances.begin(), instances.end()); }
        auto Instances() const { return RangeView(instances.begin(), instances.end()); }
        auto Entities() const { return RangeView(entities.begin(), entities.end()); }

        TComponent *GetInstance(const EntityId entityId) { return &instances[lookUp[entityId]]; }
        const TComponent *GetInstance(const EntityId entityId) const { return &instances[lookUp[entityId]]; }
        EntityId GetEntity(const ComponentId componentId) { return entities[componentId]; }
        EntityId GetEntity(const ComponentId componentId) const { return entities[componentId]; }

        bool HasEntity(const EntityId entityId) const noexcept{ return entityId < lookUp.size() && lookUp[entityId] != INVALID_INDEX; }

        void AddEntity() { lookUp.emplace_back(INVALID_INDEX); }
        void AddInstance(const EntityId entityId, TComponent &&newInstance)
        {
            lookUp[entityId] = instances.size();
            instances.push_back(std::move(newInstance));
            entities.emplace_back(entityId);
        }

        void RemoveInstance(EntityId entityId)
        {
            const auto componentId = lookUp[entityId];
            const auto lastComponentId = instances.size() - 1;

            if (componentId != lastComponentId)
            {
                const auto lastEntityId = entities[lastComponentId];
                instances[componentId] = std::move(instances[lastComponentId]);
                entities[componentId] = lastEntityId;
                lookUp[lastEntityId] = componentId;
            }

            instances.pop_back();
            entities.pop_back();
            lookUp[entityId] = INVALID_INDEX;
        }
    };

    // A container for multiple component types, which stores instances of the components and the entities they belong to.
    template <typename TDerived, typename... TComponents>
    class BaseEntityContainer : ComponentContainer<TComponents>...
    {
    public:
        template <typename TComponent>
        static constexpr bool ValidComponent = IsAnyOf<std::decay_t<TComponent>, TComponents...>;

        template <typename... TComps>
        static constexpr bool ValidComponents = (ValidComponent<TComps> && ...) &&
            AreUniqueTypes<std::decay_t<TComps>...>::value;

    private:
        template <typename T>
        using RequireComponent = std::enable_if_t<ValidComponent<T>>;
        template <typename... T>
        using RequireComponents = std::enable_if_t<ValidComponents<T...>>;

        std::size_t entityCount = 0;
        TDerived &self = static_cast<TDerived &>(*this);

        template <typename TComponent>
        ComponentContainer<TComponent> &Container() { return static_cast<ComponentContainer<std::decay_t<TComponent>> &>(*this); }
        template <typename TComponent>
        const ComponentContainer<TComponent> &Container() const { return static_cast<const ComponentContainer<std::decay_t<TComponent>> &>(*this); }

    public:
        static constexpr std::size_t ComponentCount = sizeof...(TComponents);

        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] std::size_t InstanceCount() const noexcept { return Container<TComponent>().instances.size(); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] std::size_t EntityCount() const noexcept { return Container<TComponent>().entities.size(); }
        [[nodiscard]] std::size_t EntityCount() const noexcept { return entityCount; }
        [[nodiscard]] bool IsValidEntity(const EntityId entityId) const noexcept { return entityId < entityCount; }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Instances() { return Container<TComponent>().Instances(); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Instances() const { return Container<TComponent>().Instances(); }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Entities() const { return Container<TComponent>().Entities(); }


        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] bool HasComponent(const EntityId entityId) const noexcept
        { 
            return IsValidEntity(entityId) &&
                Container<TComponent>().HasEntity(entityId);
        }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] TComponent *GetComponent(const EntityId entityId)
        {
            return HasComponent<TComponent>(entityId) ?
                Container<TComponent>().GetInstance(entityId) :
                nullptr;
        }

        template <typename... TComps, typename = RequireComponents<TComps...>>
        bool GetComponents(const EntityId entityId, TComps *&...outComponent)
        { 
            return ((outComponent = GetComponent<TComps>(entityId)) && ...);
        }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        bool AddComponent(const EntityId entityId, TComponent &&newInstance = TComponent{})
        {
            if (HasComponent<TComponent>(entityId))
                return false;

            Container<TComponent>().AddInstance(entityId, std::forward<TComponent>(newInstance));
            return true;
        }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        bool RemoveComponent(const EntityId entityId)
        {
            if (!HasComponent<TComponent>(entityId))
                return false;

            Container<TComponent>().RemoveInstance(entityId);
            return true;
        }
        
        template <typename... TComps, typename = RequireComponents<TComps...>>
        EntityId Create(TComps... initialValues)
        {
            const auto entity = entityCount;

            (Container<TComponents>().AddEntity(), ...);
            (Container<TComps>().AddInstance(entity, std::forward<TComps>(initialValues)), ...);
            
            entityCount++;
            return entity;
        }
    };

    template <typename... TComponents>
    class EntityContainer : public BaseEntityContainer<EntityContainer<TComponents...>, TComponents...> {};
}
