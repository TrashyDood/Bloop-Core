#pragma once

#include "Engine.h"
#include "Shared.h"
#include "TemplateUtils.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stack>
#include <stdexcept>
#include <utility>
#include <vector>
#include <type_traits>
#include <typeinfo>

namespace Engine::ECS::Version1
{
    // TODO:
    // Add support for component metadata and reflection, to allow for easier inspection and manipulation of components
    // at runtime. Implement a more efficient way to query entities based on multiple components, possibly using bitsets
    // or archetypes. Add support for component dependencies, so that if a component is removed, dependent components
    // are also removed. Performance profiling and optimization of the ECS system, especially for large numbers of
    // entities and components. Add support for serialization and deserialization of entities and components, to save
    // and load game states. Implement a system for handling events and messaging between entities and components, to
    // facilitate communication. Add support for component versioning, to allow for safe updates and changes to
    // component structures without breaking existing entities. Implement a system for handling entity hierarchies and
    // parent-child relationships, to allow for more complex scene structures. Add support for component pooling and
    // recycling, to reduce memory allocations and improve performance. Implement a system for handling entity tags and
    // groups, to allow for easier organization and management of entities.

    template <typename T>
    using List = std::vector<T>;
    template <typename T>
    using SparseList = std::vector<T>;

    using Index = std::size_t;
    using Generation = UInt32;

    inline constexpr Index INVALID_INDEX = std::numeric_limits<Index>::max();
    inline constexpr Generation INVALID_GENERATION = std::numeric_limits<Generation>::max();

    template <typename... TComponents>
    class EntityManager;

    template <typename... TComponents>
    struct ComponentPools;

    template <typename TComponent>
    struct ComponentPool
    {
        template <typename... TComponents>
        friend struct ComponentPools;

        List<TComponent> instances{}; // Instances of the component type.
        List<Index> entities{};       // The entities that own the component instances.
        SparseList<Index> lookUp{};   // Maps entity IDs to component instance indices.

        auto Instances()
        {
            return RangeView(instances.begin(), instances.end());
        }
        auto Instances() const
        {
            return RangeView(instances.begin(), instances.end());
        }
        auto Entities() const
        {
            return RangeView(entities.begin(), entities.end());
        }

        bool HasEntity(const Index entityIndex) const noexcept
        {
            return entityIndex < lookUp.size() && lookUp[entityIndex] != INVALID_INDEX;
        }

        TComponent *GetInstance(const Index entityIndex)
        {
            return &instances[lookUp[entityIndex]];
        }
        const TComponent *GetInstance(const Index entityIndex) const
        {
            return &instances[lookUp[entityIndex]];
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

        bool RemoveInstance(Index entityIndex) noexcept
        {
            if (!HasEntity(entityIndex))
                return false;

            const auto instanceIndex = lookUp[entityIndex];
            const auto lastComponentId = instances.size() - 1;

            if (instanceIndex != lastComponentId)
            {
                const auto lastEntityIndex = entities[lastComponentId];
                instances[instanceIndex] = std::move(instances[lastComponentId]);
                entities[instanceIndex] = lastEntityIndex;
                lookUp[lastEntityIndex] = instanceIndex;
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
        friend class EntityManager<TComponents...>;

        template <typename TComponent>
        static constexpr bool ValidComponent = IsAnyOf<std::decay_t<TComponent>, TComponents...>;

        template <typename... TComps>
        static constexpr bool ValidComponents =
            (ValidComponent<TComps> && ...) && AreUniqueTypes<std::decay_t<TComps>...>::value;

        template <typename T>
        using RequireComponent = std::enable_if_t<ValidComponent<T>>;
        template <typename... T>
        using RequireComponents = std::enable_if_t<ValidComponents<T...>>;

        template <typename TComponent, typename = RequireComponent<TComponent>>
        auto &Pool()
        {
            return static_cast<ComponentPool<std::decay_t<TComponent>> &>(*this);
        }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        const auto &Pool() const
        {
            return static_cast<const ComponentPool<std::decay_t<TComponent>> &>(*this);
        }
    };

    struct EntityHandle
    {
        const Index index;
        const Generation generation;
    };

    struct EntityPool
    {
        struct Slot
        {
            Generation generation = 0;
            bool alive = false;
        };

        std::vector<Slot> slots;
        std::stack<Index, std::vector<Index>> freeIndices;
        Index aliveCount = 0;

        [[nodiscard]] Index SlotCount() const noexcept
        {
            return slots.size();
        }
        [[nodiscard]] Index EntityCount() const noexcept
        {
            return aliveCount;
        }

        [[nodiscard]] bool IsValidEntity(const EntityHandle &entity) const noexcept
        {
            return entity.index < slots.size() && slots[entity.index].alive &&
                   slots[entity.index].generation == entity.generation;
        }

        [[nodiscard]] EntityHandle GetHandle(const Index index) const noexcept
        {
            return index < slots.size() && slots[index].alive ? EntityHandle{index, slots[index].generation}
                                                              : EntityHandle{INVALID_INDEX, INVALID_GENERATION};
        }

        EntityHandle Create()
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
        auto &CompPool()
        {
            return componentPools.template Pool<TComponent>();
        }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        const auto &CompPool() const
        {
            return componentPools.template Pool<TComponent>();
        }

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
        void SetComponents(const EntityHandle &entity, TComps &&...newComponents)
        {
            (SetComponent(entity, std::forward<TComps>(newComponents)), ...);
        }

    public:
        static constexpr Index ComponentCount = sizeof...(TComponents);

        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Instances()
        {
            return CompPool<TComponent>().Instances();
        }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Instances() const
        {
            return CompPool<TComponent>().Instances();
        }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] auto Entities()
        {
            return CompPool<TComponent>().Entities();
        }

        [[nodiscard]] std::size_t EntityCount() const noexcept
        {
            return entityPool.EntityCount();
        }
        [[nodiscard]] bool IsValidEntity(const EntityHandle &entity) const noexcept
        {
            return entityPool.IsValidEntity(entity);
        }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] Index InstanceCount() const noexcept
        {
            return CompPool<TComponent>().instances.size();
        }
        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] EntityHandle GetEntityHandle(const Index index) const noexcept
        {
            return entityPool.GetHandle(index);
        }

        template <typename TComponent, typename = RequireComponent<TComponent>>
        [[nodiscard]] bool HasComponent(const EntityHandle &entity) const noexcept
        {
            return IsValidEntity(entity) && CompPool<TComponent>().HasEntity(entity.index);
        }

        template <typename... TComps, typename = RequireComponents<TComps...>>
        bool GetComponents(const EntityHandle &entity, TComps *&...outComponents) noexcept
        {
            if (!IsValidEntity(entity))
            {
                ((outComponents = nullptr), ...);
                return false;
            }

            ((outComponents = CompPool<TComps>().GetInstance(entity.index)), ...);
            return ((outComponents != nullptr) && ...);
        }

        template <typename... TComps, typename = RequireComponents<TComps...>>
        EntityHandle Create(TComps &&...initialComponents)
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

        template <typename TComponent, typename = RequireComponent<TComponent>>
        void ForEachInstance(const std::function<void(const EntityHandle &, TComponent &, const Index)> &callback)
        {
            auto &pool = CompPool<TComponent>();
            for (Index i = 0; i < pool.instances.size(); ++i)
            {
                const Index entityIndex = pool.entities[i];
                const EntityHandle entity = entityPool.GetHandle(entityIndex);
                if (IsValidEntity(entity))
                    callback(entity, pool.instances[i], i);
            }
        }
    };
} // namespace Engine::ECS::Version1

namespace Engine::ECS::Archetypes
{
    constexpr std::size_t ChunkByteSize = 16 * 1024; // 16 KB

    using ComponentId = UInt32;

    // Represents an entity in the ECS system, identified by its index and generation.
    struct Entity {  UInt32 index, generation; };

    // Represents a specific location of an entity within an archetype, identified by the chunk index and row within that chunk.
    struct EntitySlot { std::size_t chunkIndex, row; };

    // Represents a component type in the ECS system, including its unique ID, size, and alignment requirements.
    struct ComponentInfo
    {
        const ComponentId id;
        const std::size_t size, alignment;

        template <typename TComponent>
        static ComponentInfo Create() { return {typeid(TComponent).hash_code(), sizeof(TComponent), alignof(TComponent)}; }
        template <typename... TComponents>
        static std::vector<ComponentInfo> CreateMany() { return {Create<TComponents>()...}; }
    };

    // Represents a chunk of memory that can hold multiple entities and their associated component data.
    struct Chunk
    {
        std::size_t count = 0;
        alignas(std::max_align_t) std::byte data[ChunkByteSize];
    };

    // Aligns the given offset up to the nearest multiple of the specified alignment.
    inline std::size_t AlignUp(std::size_t offset, std::size_t alignment)
    {
        return (offset + alignment - 1) / alignment * alignment;
    }

    // Represents an archetype in the ECS system, which is a collection of entities that share the same set of component types.
    struct Archetype
    {
        std::size_t entitiesPerChunk = 0;
        std::vector<ComponentInfo> componentTypes;
        std::vector<std::size_t> componentStartBytes;
        std::vector<std::unique_ptr<Chunk>> chunks;

        [[nodiscard]] std::size_t ComponentCount() const noexcept { return componentTypes.size(); } 

        [[nodiscard]] bool ValidSlot(const EntitySlot &slot) const noexcept
        {
            return slot.chunkIndex < chunks.size() &&
                slot.row < chunks[slot.chunkIndex]->count;
        }

        template <typename TComponent>
        [[nodiscard]] bool ValidComponent() const noexcept
        {
            const ComponentId componentId = ComponentInfo::Create<TComponent>().id;
            for (const ComponentInfo &componentType : componentTypes)
                if (componentType.id == componentId)
                    return true;
            return false;
        }

        // Call once after filling componentTypes.
        void ComputeLayout()
        {
            std::size_t bytesPerEntity = sizeof(Entity);
            for (const ComponentInfo &componentType : componentTypes)
                bytesPerEntity += componentType.size;

            componentStartBytes.resize(componentTypes.size());

            for (std::size_t capacity = ChunkByteSize / bytesPerEntity; capacity > 0; --capacity)
            {
                std::size_t offset = capacity * sizeof(Entity);

                for (std::size_t typeIndex = 0; typeIndex < componentTypes.size(); ++typeIndex)
                {
                    offset = AlignUp(offset, componentTypes[typeIndex].alignment);
                    componentStartBytes[typeIndex] = offset;
                    offset += capacity * componentTypes[typeIndex].size;
                }

                if (offset <= ChunkByteSize)
                {
                    entitiesPerChunk = capacity;
                    return;
                }
            }

            entitiesPerChunk = 0;
        }

        EntitySlot AddEntity(Entity entity)
        {
            if (chunks.empty() || chunks.back()->count == entitiesPerChunk)
                chunks.push_back(std::make_unique<Chunk>());

            Chunk &chunk = *chunks.back();
            const std::size_t row = chunk.count++;

            std::construct_at(reinterpret_cast<Entity *>(chunk.data) + row, entity);

            return {chunks.size() - 1, row};
        }

        template <typename TComponent> requires std::is_trivially_copyable_v<TComponent>
        void SetComponent(EntitySlot slot, ComponentId componentId, const TComponent &value)
        {
            assert(ValidSlot(slot)) && "invalid entity slot");
            assert(ValidComponent<TComponent>()) && "invalid component type");

            for (std::size_t typeIndex = 0; typeIndex < componentTypes.size(); ++typeIndex)
            {
                if (componentTypes[typeIndex].id == componentId)
                {
                    std::byte *partition = chunks[slot.chunkIndex]->data + componentStartBytes[typeIndex];
                    std::construct_at(reinterpret_cast<TComponent *>(partition) + slot.row, value);
                    return;
                }
            }

            assert(false && "archetype does not have this component");
        }

        // Returns the entity that moved into the freed slot, if any.
        std::optional<Entity> RemoveEntity(const EntitySlot &slot)
        {
            assert(ValidSlot(slot) && "invalid entity slot");

            Chunk &lastChunk = *chunks.back();
            const std::size_t lastRow = lastChunk.count - 1;
            const bool isLastSlot = slot.chunkIndex == chunks.size() - 1 && slot.row == lastRow;

            std::optional<Entity> movedEntity;

            if (!isLastSlot)
            {
                Chunk &targetChunk = *chunks[slot.chunkIndex];

                Entity *targetIds = reinterpret_cast<Entity *>(targetChunk.data);
                Entity *lastIds = reinterpret_cast<Entity *>(lastChunk.data);
                targetIds[slot.row] = lastIds[lastRow];
                movedEntity = targetIds[slot.row];

                for (std::size_t typeIndex = 0; typeIndex < componentTypes.size(); ++typeIndex)
                {
                    const std::size_t componentSize = componentTypes[typeIndex].size;
                    std::byte *targetPartition = targetChunk.data + componentStartBytes[typeIndex];
                    std::byte *lastPartition = lastChunk.data + componentStartBytes[typeIndex];
                    std::memcpy(targetPartition + slot.row * componentSize, lastPartition + lastRow * componentSize,
                        componentSize);
                }
            }

            --lastChunk.count;
            if (lastChunk.count == 0)
                chunks.pop_back();

            return movedEntity;
        }
    };
} // namespace Engine::ECS::Archetypes