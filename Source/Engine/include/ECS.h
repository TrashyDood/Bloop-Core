#pragma once

#include "Shared.h"
#include "Engine.h"

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>
#include <functional>

namespace Engine
{
    using EntityId = Int32;

    namespace ECSArchetypes
    {
        template <typename T>
        using List = std::vector<T>;
        template <typename T>
        using ComponentList = List<T>;

        template <typename TComponent>
        struct ComponentStorage
        {
            ComponentList<TComponent> instances;

            template <typename... TArgs>
            void Add(TArgs&&... args) { instances.emplace_back(std::forward<TArgs>(args)...); }
            void Add(TComponent &&newInstance) { instances.push_back(std::move(newInstance)); }
        };

        template <typename TDerived, typename... TComponents>
        class EntityArchetype : public ComponentStorage<TComponents>...
        {
        public:
            template <typename T>
            static constexpr bool IsComponent = IsAnyOf<T, TComponents...>;
            static constexpr std::size_t ComponentCount = sizeof...(TComponents);

        private:
            using Archetype = TDerived;
            std::size_t entityCount = 0;
            Archetype &self = static_cast<Archetype &>(*this);

        protected:
            template <typename TComponent>
            ComponentStorage<TComponent> &Storage() { return static_cast<ComponentStorage<TComponent> &>(*this); }

            // Add a new instance to given component.
            template <typename TComponent>
            void AddInstance(TComponent &&newInstance)
            {
                Storage<std::decay_t<TComponent>>().
                    Add(std::forward<TComponent>(newInstance));
            }

            // Add a new default instance to given component.
            template <typename TComponent, typename... TInitial>
            void AddInstance()
            {
                if constexpr (!IsAnyOf<TComponent, TInitial...>)
                    Storage<TComponent>().Add();
            }

            // Add a new instance to every component.
            template <typename... TInitial>
            void AddInstances(TInitial &&...newValues)
            {
                (AddInstance(std::forward<TInitial>(newValues)), ...);
                (AddInstance<TComponents, TInitial...>(), ...);
            }

            // Gets all component instances associated with an entity.
            template <typename... TComps>
            void EntityComponents(const EntityId entity, TComps *&... outComponent)
            { 
                ((outComponent = &Instances<TComps>()[entity]), ...);
            }

        public:
            template <typename TComponent>
            ComponentList<TComponent> &Instances() { return Storage<TComponent>().instances; }
            [[nodiscard]]
            bool ValidEntity(const EntityId entity) const noexcept { return entity >= 0 && static_cast<std::size_t>(entity) < entityCount; }
            [[nodiscard]]
            std::size_t Count() const noexcept { return entityCount; }

            // Get desired components from a given entity id.
            template <typename... TComps>
            bool Get(const EntityId entity, TComps *&...outComponent)
            {
                if (!ValidEntity(entity)) return false;

                EntityComponents(entity, outComponent...);
                return true;
            }

            template <typename TComp>
            TComp *Get(const EntityId entity)
            {
                if (!ValidEntity) return nullptr;

                TComp *result;
                EntityComponents(entity, result);
                return result;
            }

            // Create a new entity with given components.
            template <typename... TInitial>
            EntityId Create(TInitial &&...initialValues)
            {
                const auto entity = entityCount;
                AddInstances(std::forward<TInitial>(initialValues)...);
                entityCount++;
                return entity;
            }

            // Create a new entity with given components and initializer function callback.
            template <typename... TComps, typename... TInitial>
            EntityId CreateInit(void (*callback)(Archetype &, EntityId, TComps &...), TInitial &&...initialValues)
            {
                const EntityId entity = Create(std::forward<TInitial>(initialValues)...);
                callback(self, entity, Instances<TComps>()[entity]...);
                return entity;
            }
        };
    }
}
