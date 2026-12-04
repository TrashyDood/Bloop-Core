#pragma once

#include "Shared.h"
#include "Engine.h"
#include "TemplateUtils.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>
#include <functional>

#define INVALID_INDEX std::numeric_limits<std::size_t>::max()

namespace Engine
{
    using EntityId = std::size_t;

    template <typename T>
    using List = std::vector<T>;

    // A container for a single component type, which stores instances of the component and the entities they belong to.
    template <typename TComponent>
    struct ComponentContainer
    {
        mutable List<TComponent> instances{}; // What instances of the component type exist.
        mutable List<EntityId> entities{}; // What entites the instances belong to.
        mutable List<std::size_t> entityLookup{}; // Maps entity IDs to instance indices in the instances list.

        auto Instances() const { return IteratorRange(instances.begin(), instances.end()); }
        auto Entities() const { return IteratorRange(entities.begin(), entities.end()); }

        std::size_t Count() const noexcept { return instances.size(); }
        std::size_t EntityCount() const noexcept { return entities.size(); }

        std::size_t GetInstanceIndex(const EntityId entityId) const noexcept { return entityLookup[entityId]; }
        EntityId GetEntityId(const std::size_t instanceIndex) const noexcept { return entities[instanceIndex]; }

        TComponent *GetInstance(const EntityId entityId) const { return &instances[GetInstanceIndex(entityId)]; }

        bool ValidEntity(const EntityId entityId) const noexcept
        {
            return entityId < entityLookup.size() &&
                entityLookup[entityId] < instances.size();
        }

        void AddEntity() { entityLookup.emplace_back(INVALID_INDEX); }
        void AddInstance(const EntityId entityId, TComponent &&newInstance)
        {
            entityLookup[entityId] = instances.size();
            instances.push_back(std::move(newInstance));
            entities.emplace_back(entityId);
        }
    };

    // A container for multiple component types, which stores instances of the components and the entities they belong to.
    template <typename TDerived, typename... TComponents>
    class BaseEntityContainer : ComponentContainer<TComponents>...
    {
        static_assert(sizeof...(TComponents) > 0, "Entity container must have at least one component type.");

    public:
        static constexpr std::size_t ComponentCount = sizeof...(TComponents);

        template <typename TComponent>
        static constexpr bool ValidComponent = IsAnyOf<std::decay_t<TComponent>, TComponents...>;

        template <typename... TComps>
        static constexpr bool ValidComponents = ((ValidComponent<TComps> && ...) &&
            AreUniqueTypes<std::decay_t<TComps>...>::value &&
            sizeof...(TComps) <= sizeof...(TComponents));

    private:
        template <typename T>
        using RequireComponent = std::enable_if_t<ValidComponent<T>>;

        using EntityContainerType = TDerived;
        EntityContainerType &self = static_cast<EntityContainerType &>(*this);
        std::size_t entityCount = 0;

        template <typename TComponent>
        [[nodiscard]]
        ComponentContainer<TComponent> &Container() { return static_cast<ComponentContainer<std::decay_t<TComponent>> &>(*this); }
        template <typename TComponent>
        [[nodiscard]]
        const ComponentContainer<TComponent> &Container() const { return static_cast<const ComponentContainer<std::decay_t<TComponent>> &>(*this); }

        template <typename... TComps>
        void AddInstances(TComps &&... initialValues)
        {
            (Container<TComponents>().AddEntity(), ...);
            (Container<TComps>().AddInstance(entityCount, std::forward<TComps>(initialValues)), ...);
        }

    public:
        [[nodiscard]]
        std::size_t EntityCount() const noexcept { return entityCount; }
        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        std::size_t EntityCount() const noexcept { return Container<TComponent>().EntityCount(); }
        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        std::size_t InstanceCount() const noexcept { return Container<TComponent>().Count(); }

        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        ComponentContainer<std::decay_t<TComponent>> &GetContainer() { return Container<TComponent>(); }

        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        const ComponentContainer<std::decay_t<TComponent>> &GetContainer() const { return Container<TComponent>(); }

        template <typename TComponent>
        [[nodiscard]]
        bool HasComponent(const EntityId entityId) const noexcept { return Container<TComponent>().ValidEntity(entityId); }
        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        TComponent *GetComponent(const EntityId entityId) { return HasComponent<TComponent>(entityId) ? Container<TComponent>().GetInstance(entityId) : nullptr; }
        template <typename... TComps, typename = std::enable_if_t<ValidComponents<TComps...>>>
        bool GetComponents(const EntityId entityId, TComps *&...outComponent) { return ((outComponent = GetComponent<TComps>(entityId)) && ...); }

        // Create a new entity with given components.
        template <typename... TComps, typename = std::enable_if_t<ValidComponents<TComps...>>>
        EntityId Create(TComps... initialValues)
        {
            const auto entity = entityCount;
            if constexpr (sizeof...(TComps) > 0)
                AddInstances(std::move(initialValues)...);
            else
                AddInstances(TComponents{}...); // Add default instances for all components if no initial values are provided.
            entityCount++;
            return entity;
        }

        // Create a new entity with given components and initializer function callback.
        template <typename... TComps, typename... TInitialValues, typename = std::enable_if_t<ValidComponents<TComps...> && ValidComponents<TInitialValues...>>>
        EntityId Create(void (*callback)(EntityContainerType &, EntityId, TComps &...), TInitialValues &&...initialValues)
        {
            const EntityId entity = Create(std::forward<TInitialValues>(initialValues)...);
            callback(self, entity, *GetComponent<TComps>(entity)...);
            return entity;
        }
    };

    template <typename... TComponents>
    class EntityContainer : public BaseEntityContainer<EntityContainer<TComponents...>, TComponents...> {};

    template <typename TEntityContainer, typename... TComponents>
    struct Entity
    {
        static_assert(TEntityContainer::template ValidComponents<TComponents...>, "Entity container does not contain the given component types.");
        static_assert(sizeof...(TComponents) > 0, "Entity must have at least one component type.");

        EntityId id = INVALID_INDEX;
        TEntityContainer &owner;

    private:
        template <typename TComponent>
        static TComponent GetInitialValue() { return TComponent{}; }

        template <typename TComponent, typename TInitialValue, typename... TInitialValues>
        static TComponent GetInitialValue(TInitialValue &&initialValue, TInitialValues &&...initialValues)
        {
            if constexpr (std::is_same_v<TComponent, std::decay_t<TInitialValue>>)
                return std::forward<TInitialValue>(initialValue);
            else
                return GetInitialValue<TComponent>(std::forward<TInitialValues>(initialValues)...);
        }

    public:
        static constexpr std::size_t ComponentCount = sizeof...(TComponents);

        template <typename TComponent>
        static constexpr bool ValidComponent = IsAnyOf<std::decay_t<TComponent>, TComponents...> &&
            TEntityContainer::template ValidComponent<TComponent>;

        template <typename... TComps>
        static constexpr bool ValidComponents = ((ValidComponent<TComps> && ...) &&
            AreUniqueTypes<std::decay_t<TComps>...>::value &&
            sizeof...(TComps) <= sizeof...(TComponents));

        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        TComponent *Get() { return owner.template GetComponent<TComponent>(id); }

        template <typename... TComps, typename = std::enable_if_t<ValidComponents<TComps...>>>
        bool GetComponents(TComps *&...outComponent) { return owner.template GetComponents<TComps...>(id, outComponent...); }

        template <typename... TComps, typename = std::enable_if_t<ValidComponents<TComps...>>>
        static Entity<TEntityContainer, TComponents...> Create(TEntityContainer &owner, TComps &&...initialValues)
        {
            return Entity<TEntityContainer, TComponents...>{
                owner.template Create(GetInitialValue<TComponents>(std::forward<TComps>(initialValues)...)...),
                owner};
        }
    };
}
