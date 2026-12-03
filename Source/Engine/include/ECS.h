#pragma once

#include "Shared.h"
#include "Engine.h"
#include "TemplateUtils.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>
#include <functional>

#define INVALID_INDEX -1

namespace Engine
{
    using EntityId = Int32;

    template <typename T>
    using List = std::vector<T>;

    template <typename TDerived, typename... TComponents>
    class BaseEntityArchetype;

    template <typename TComponent>
    class ComponentStorage
    {
        mutable List<TComponent> instances{};
        mutable List<EntityId> instanceToEntity{};
        mutable List<std::size_t> entityToInstance{};

        template <typename TDerived, typename... TComponents>
        friend class BaseEntityArchetype;

        void AddEntity() { entityToInstance.push_back(INVALID_INDEX); }
        void AddInstance(const EntityId entityId, TComponent &&newInstance)
        {
            entityToInstance[entityId] = instances.size();
            instances.push_back(std::move(newInstance));
            instanceToEntity.push_back(entityId);
        }

    public:
        [[nodiscard]] auto Instances() const { return IteratorRange(instances.begin(), instances.end()); }
        [[nodiscard]] auto Entities() const { return IteratorRange(instanceToEntity.begin(), instanceToEntity.end()); }
        [[nodiscard]] auto EntityToInstanceIndices() const { return IteratorRange(entityToInstance.begin(), entityToInstance.end()); }

        [[nodiscard]] std::size_t Count() const noexcept { return instances.size(); }
        [[nodiscard]] std::size_t GetInstanceIndex(const EntityId entityId) const noexcept { return entityToInstance[entityId]; }
        [[nodiscard]] EntityId GetEntityId(const std::size_t instanceIndex) const noexcept { return instanceToEntity[instanceIndex]; }

        [[nodiscard]] TComponent *operator[](const EntityId entityId) const { return &instances[entityToInstance[entityId]]; }

        [[nodiscard]] bool HasInstance(const EntityId entityId) const noexcept
        { 
            return entityId >= 0 &&
                entityId < entityToInstance.size() &&
                entityToInstance[entityId] != INVALID_INDEX;
        }
    };

    template <typename TDerived, typename... TComponents> // TDerived = CRTP for whatever class inherits this, TAligned if the number of component instances for types should be the same.
    class BaseEntityArchetype : ComponentStorage<TComponents>...
    {
        static_assert(sizeof...(TComponents) > 0, "Entity archetype must have at least one component type.");

    public:
        static constexpr std::size_t ComponentCount = sizeof...(TComponents);

        template <typename TComponent>
        static constexpr bool ValidComponent = IsAnyOf<std::decay_t<TComponent>, TComponents...>;

        template <typename... TComps>
        static constexpr bool ValidComponents = ((ValidComponent<TComps> && ...) &&
            AreUniqueTypes<std::decay_t<TComps>...>::value &&
            sizeof...(TComps) <= sizeof...(TComponents));

    private:
        using Archetype = TDerived;
        Archetype &self = static_cast<Archetype &>(*this);
        std::size_t entityCount = 0;

        template <typename TComponent>
        [[nodiscard]]
        ComponentStorage<TComponent> &Storage() { return static_cast<ComponentStorage<std::decay_t<TComponent>> &>(*this); }

        template <typename TComponent>
        void AddInstance(TComponent &&newInstance) { Storage<TComponent>().AddInstance(entityCount, std::forward<TComponent>(newInstance)); }

        template <typename TComponent>
        void AddEntity() { Storage<TComponent>().AddEntity(); }

        template <typename... TComps>
        void AddInstances(TComps &&... initialValues)
        { 
            (AddEntity<TComponents>(), ...); // Add new entities.
            (AddInstance(std::forward<TComps>(initialValues)), ...); // Add new instances for the given components.
        }

    public:
        [[nodiscard]]
        std::size_t Count() const noexcept { return entityCount; }
        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        const ComponentStorage<TComponent> &GetStorage() const { return static_cast<const ComponentStorage<std::decay_t<TComponent>> &>(*this); }

        template <typename TComponent>
        [[nodiscard]]
        bool HasComponent(const EntityId entityId) const noexcept { return GetStorage<TComponent>().HasInstance(entityId); }
        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]]
        TComponent *GetComponent(const EntityId entityId) { return HasComponent<TComponent>(entityId) ? Storage<TComponent>()[entityId] : nullptr; }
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
        EntityId Create(void (*callback)(Archetype &, EntityId, TComps &...), TInitialValues &&...initialValues)
        {
            const EntityId entity = Create(std::forward<TInitialValues>(initialValues)...);
            callback(self, entity, *Storage<TComps>().GetInstances()[entity]...);
            return entity;
        }
    };

    template <typename... TComponents>
    class EntityArchetype : public BaseEntityArchetype<EntityArchetype<TComponents...>, TComponents...> {};

    template <typename TEntityArchetype, typename... TComponents>
    struct Entity
    {
        static_assert(TEntityArchetype::template ValidComponents<TComponents...>, "Entity archetype does not contain the given component types.");
        static_assert(sizeof...(TComponents) > 0, "Entity must have at least one component type.");

        EntityId id = INVALID_INDEX;
        TEntityArchetype &owner;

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
            TEntityArchetype::template ValidComponent<TComponent>;

        template <typename... TComps>
        static constexpr bool ValidComponents = ((ValidComponent<TComps> && ...) &&
            AreUniqueTypes<std::decay_t<TComps>...>::value &&
            sizeof...(TComps) <= sizeof...(TComponents));

        template <typename TComponent, typename = std::enable_if_t<ValidComponent<TComponent>>>
        [[nodiscard]] TComponent *Get() { return owner.template Get<TComponent>(id); }

        template <typename... TComps, typename = std::enable_if_t<ValidComponents<TComps...>>>
        bool GetComponents(TComps *&...outComponent) { return owner.template GetComponents<TComps...>(id, outComponent...); }

        template <typename... TComps, typename = std::enable_if_t<ValidComponents<TComps...>>>
        static Entity<TEntityArchetype, TComponents...> Create(TEntityArchetype &owner, TComps &&...initialValues)
        {
            return Entity<TEntityArchetype, TComponents...>{
                owner.template Create(GetInitialValue<TComponents>(std::forward<TComps>(initialValues)...)...),
                owner};
        }
    };
}
