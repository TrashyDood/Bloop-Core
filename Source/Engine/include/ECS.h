#pragma once

#include "Shared.h"
#include "Engine.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>
#include <functional>

#define NULL_ENTITY -1

namespace Engine
{
    using EntityId = Int32;

    template <typename T>
    using List = std::vector<T>;
    template <typename T>
    using ComponentList = List<T>;

    template <typename TComponent>
    struct ComponentStorage
    {
        ComponentList<TComponent> instances{};

        [[nodiscard]] std::size_t Count() const { return instances.size(); }

        template <typename... TArgs>
        //void Add(TArgs &&...args) { instances.emplace_back(std::forward<TArgs>(args)...); }
        void Add(TComponent &&newInstance) { instances.push_back(std::move(newInstance)); }
    };

    template <typename TDerived, bool TAligned, typename... TComponents> // TDerived = CRTP for whatever class inherits this, TAligned if the number of component instances for types should be the same.
    class BaseEntityArchetype : public ComponentStorage<TComponents>...
    {
    public:
        template <typename TComponent>
        static constexpr bool IsComponent = IsAnyOf<std::decay_t<TComponent>, TComponents...>;
        static constexpr std::size_t ComponentCount = sizeof...(TComponents);

    private:
        using Archetype = TDerived;
        Archetype &self = static_cast<Archetype &>(*this);
        std::size_t entityCount = 0;

        template <typename TComponent>
        void AddInstance(TComponent &&newInstance)
        {
            //if (GetStorage<TComponent>().Count() < entityCount)
                GetStorage<TComponent>().Add(std::forward<TComponent>(newInstance));
        }

        template <typename... TInitialValues>
        void AddInstances(TInitialValues &&... initialValues)
        {
            (AddInstance(std::move(initialValues)), ...);
            //if constexpr (TAligned) (AddInstance(TInitialValues{}), ...);
        }

    public:
        template <typename TComponent>
        [[nodiscard]]
        ComponentList<TComponent> &GetInstances() { return GetStorage<TComponent>().instances; }
        template <typename TComponent>
        [[nodiscard]]
        const ComponentList<TComponent> &GetInstances() const { return GetStorage<TComponent>().instances; }
        template <typename TComponent>
        [[nodiscard]]
        ComponentStorage<TComponent> &GetStorage() { return static_cast<ComponentStorage<std::decay_t<TComponent>> &>(*this); }
        template <typename TComponent>
        [[nodiscard]]
        const ComponentStorage<TComponent> &GetStorage() const { return static_cast<const ComponentStorage<std::decay_t<TComponent>> &>(*this); }

        template <typename TComponent>
        bool ValidEntity(const EntityId entityId) const noexcept { return entityId >= 0 && entityId < GetStorage<TComponent>().Count(); }

        [[nodiscard]]
        std::size_t Count() const noexcept { return entityCount; }

        template <typename TComponent>
        [[nodiscard]]
        TComponent *Get(const EntityId entityId)
        {
            static_assert(IsComponent<TComponent>, "Output value must be a component type.");

            if (!ValidEntity<TComponent>(entityId))
                return nullptr;

            return &GetInstances<TComponent>()[static_cast<std::size_t>(entityId)];
        }

        // Get desired components from a given entity id.
        template <typename... TComps>
        bool Get(const EntityId entityId, TComps *&...outComponent)
        {
            static_assert((IsComponent<TComps> && ...), "Output values must be component types.");

            return ((outComponent = Get<TComps>(entityId)) && ...);
        }

        // Create a new entity with given components.
        template <typename... TInitialValues, typename = std::enable_if_t<(IsComponent<TInitialValues> && ...)>>
        EntityId Create(TInitialValues... initialValues)
        {
            const auto entity = entityCount;

            if constexpr (sizeof...(TInitialValues) > 0)
                AddInstances(std::move(initialValues)...); // If we're passing values create entity with only those.
            else
                AddInstances((TInitialValues{})...); // If not create entity with all defaults.
                
            entityCount++;
            return entity;
        }

        // Create a new entity with given components and initializer function callback.
        template <typename... TComps, typename... TInitialValues>
        EntityId Create(void (*callback)(Archetype &, EntityId, TComps &...), TInitialValues &&...initialValues)
        {
            const EntityId entity = Create(std::forward<TInitialValues>(initialValues)...);
            callback(self, entity, GetInstances<TComps>()[entity]...);
            return entity;
        }

        template <typename... TComps>
        struct Entity
        {
            static_assert((IsComponent<TComps> && ...), "Types must be components.");

            template <typename TComponent>
            static constexpr bool HasComponent = IsAnyOf<TComponent, TComps...>;

            const EntityId id = NULL_ENTITY;
            Archetype &owner;

            template <typename TComponent, typename... TInitialValues>
            TComponent GetInitialValue(TInitialValues &&...initialValues)
            {
                if constexpr (IsAnyOf<TComponent, TInitialValues...>)
                    return (TComponent(std::forward<TInitialValues>(initialValues)), ...);
                else
                    return TComponent{};
            }

            template <typename... TInitialValues>
            static Entity CreateNew(Archetype &owner, TInitialValues &&...initialValues)
            {
                EntityId id = owner.Create(GetInitialValue<TComps>(std::forward<TInitialValues>(initialValues)...)...);
                return Entity{id, owner};
            }
        };
    };

    template <bool TAligned, typename... TComponents>
    class EntityArchetype : public BaseEntityArchetype<EntityArchetype<TAligned, TComponents...>, TAligned, TComponents...> {};
}
