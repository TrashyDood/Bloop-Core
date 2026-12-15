#pragma once

#include "Engine.h"
#include "Shared.h"
#include "TemplateUtils.h"
#include "Bitset.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <type_traits>
#include <tuple>
#include <utility>
#include <vector>

namespace Engine::ECS::Archetypes
{
    inline constexpr std::size_t ChunkByteSize = 16 * 1024; // 16 KB
    inline constexpr std::size_t ChunkAlignment = 64;       // cache line, also the max supported component alignment
    inline constexpr std::size_t INVALID_ID = std::numeric_limits<std::size_t>::max();

    // Plain value types (no const members) so they can live in vectors, optionals and slot tables.
    struct EntityHandle { UInt32 index, generation; };
    struct EntitySlot { std::size_t chunkIndex, row; };
    struct ComponentInfo
    {
        std::size_t id = INVALID_ID, size = 0, alignment = 0;
        void (*copyConstruct)(void *, const void *) = nullptr;
        void (*moveConstruct)(void *, void *) = nullptr;
        void (*destroy)(void *) = nullptr;
    };
    struct alignas(ChunkAlignment) Chunk { alignas(ChunkAlignment) std::byte data[ChunkByteSize]; };

    template <typename T>
    concept Component =
        std::is_object_v<T> &&
        std::is_copy_constructible_v<T> &&
        std::is_move_constructible_v<T> &&
        std::is_destructible_v<T> &&
        alignof(T) <= ChunkAlignment &&
        sizeof(T) <= ChunkByteSize;

    template <typename TCallback, typename... Ts>
    concept ForEachCallback =
        std::is_invocable_v<TCallback &, const EntityHandle &, Ts &...> ||
        std::is_invocable_v<TCallback &, Ts &...>;

    // Rounds offset up to the next multiple of alignment (alignment must be a power of two).
    [[nodiscard]] constexpr std::size_t AlignUp(const std::size_t offset, const std::size_t alignment) noexcept
    {
        return (offset + alignment - 1) & ~(alignment - 1);
    }

    class ComponentRegistry
    {
        template <typename T>
        struct IdOf { inline static std::size_t value = INVALID_ID; };

        inline static constexpr std::size_t Capacity = 128;
        inline static std::array<ComponentInfo, Capacity> registry{};
        inline static std::size_t registryCount = 0;
        inline static std::shared_mutex registryMutex{};

        static std::size_t RegisterComponent(const std::size_t size, const std::size_t alignment,
            void (*copyConstruct)(void *, const void *),
            void (*moveConstruct)(void *, void *),
            void (*destroy)(void *));

        template <typename T>
        static void CopyConstruct(void *destination, const void *source)
        {
            std::construct_at(static_cast<T *>(destination), *static_cast<const T *>(source));
        }

        template <typename T>
        static void MoveConstruct(void *destination, void *source)
        {
            std::construct_at(static_cast<T *>(destination), std::move(*static_cast<T *>(source)));
        }

        template <typename T>
        static void Destroy(void *component)
        {
            std::destroy_at(static_cast<T *>(component));
        }

    public:
        ComponentRegistry() = delete;

        [[nodiscard]] static std::size_t Count() noexcept { return registryCount; }
        [[nodiscard]] static bool ValidId(const std::size_t id) noexcept { return id < registryCount; }
        [[nodiscard]] static const ComponentInfo &GetComponentInfo(const std::size_t id) { return registry[id]; }

        template <typename T>
        static std::size_t Id() { return IdOf<std::remove_cvref_t<T>>::value; }

        template <typename T> requires Component<std::remove_cvref_t<T>>
        static std::size_t Register()
        {
            using U = std::remove_cvref_t<T>;
            static const std::size_t id = (IdOf<U>::value = RegisterComponent(
                sizeof(U), alignof(U), CopyConstruct<U>, MoveConstruct<U>, Destroy<U>));
            return id;
        }

        template <typename... T> requires (Component<std::remove_cvref_t<T>> && ...)
        static void RegisterSeveral() { (Register<T>(), ...); }
    };

    class ArchetypeLayout
    {
    public:
        struct Column { const ComponentInfo &component; std::size_t offset; };

        explicit ArchetypeLayout(std::vector<std::size_t> componentIds)
        {
            std::ranges::sort(componentIds);
            const auto [dupFirst, dupLast] = std::ranges::unique(componentIds);
            componentIds.erase(dupFirst, dupLast);

            columns.reserve(componentIds.size());
            for (const std::size_t id : componentIds)
            {
                columns.push_back({ ComponentRegistry::GetComponentInfo(id), 0 });
                flags.Set(id);
            }

            // Sparse id -> column lookup. Ids are sorted, so the last one is the largest.
            columnOfId.assign(componentIds.empty() ? 0 : componentIds.back() + 1, NoColumn);
            for (std::size_t i = 0; i < componentIds.size(); ++i)
                columnOfId[componentIds[i]] = static_cast<std::uint32_t>(i);

            ComputeOffsets();
        }

        [[nodiscard]] std::size_t EntitiesPerChunk() const noexcept { return entitiesPerChunk; }
        [[nodiscard]] std::size_t ComponentCount() const noexcept { return columns.size(); }
        [[nodiscard]] const std::vector<Column> &Columns() const noexcept { return columns; }
        [[nodiscard]] const Column &ColumnOf(const std::size_t componentId) const noexcept { return columns[columnOfId[componentId]]; }
        [[nodiscard]] bool HasComponent(const std::size_t componentId) const noexcept { return flags[componentId]; }

        template <typename... TComponents>
        [[nodiscard]] bool HasComponents() const noexcept { return (HasComponent(ComponentRegistry::Id<TComponents>()) && ...); }

    private:
        static constexpr std::uint32_t NoColumn = std::numeric_limits<std::uint32_t>::max();

        std::size_t entitiesPerChunk = 0;
        std::vector<Column> columns;
        std::vector<std::uint32_t> columnOfId;
        Bitset<> flags;

        // Finds the largest capacity whose handle array plus aligned columns fit in a chunk.
        void ComputeOffsets()
        {
            std::size_t bytesPerEntity = sizeof(EntityHandle);
            for (const Column &column : columns)
                bytesPerEntity += column.component.size;

            for (std::size_t capacity = ChunkByteSize / bytesPerEntity; capacity > 0; --capacity)
            {
                std::size_t offset = capacity * sizeof(EntityHandle);
                for (Column &column : columns)
                {
                    offset = AlignUp(offset, column.component.alignment);
                    column.offset = offset;
                    offset += capacity * column.component.size;
                }

                if (offset <= ChunkByteSize)
                {
                    entitiesPerChunk = capacity;
                    return;
                }
            }

            assert(false && "entity too large for a 16kb chunk.");
        }
    };

    class Archetype
    {
        ArchetypeLayout layout;
        std::vector<std::unique_ptr<Chunk>> chunks;
        std::size_t lastChunkCount = 0; // Number of entities in the latest chunk.

        [[nodiscard]] static EntityHandle *Handles(Chunk &chunk) noexcept { return reinterpret_cast<EntityHandle *>(chunk.data); }

    public:
        explicit Archetype(std::vector<std::size_t> componentIds) : layout(std::move(componentIds)) {}

        [[nodiscard]] const ArchetypeLayout &Layout() const noexcept { return layout; }
        [[nodiscard]] std::size_t ChunkCount() const noexcept { return chunks.size(); }
        [[nodiscard]] std::size_t EntityCount() const noexcept { return (chunks.size() - !chunks.empty()) * layout.EntitiesPerChunk() + lastChunkCount; }
        [[nodiscard]] std::size_t ChunkEntityCount(const std::size_t chunkIndex) const noexcept { return chunkIndex + 1 == chunks.size() ? lastChunkCount : layout.EntitiesPerChunk(); }
        [[nodiscard]] std::byte *ColumnData(const std::size_t chunkIndex, const std::size_t id) { return chunks[chunkIndex]->data + layout.ColumnOf(id).offset; }

        void AppendEntityHandles(std::vector<EntityHandle> &out) const
        {
            for (std::size_t chunk = 0; chunk < ChunkCount(); ++chunk)
            {
                const EntityHandle *handles = reinterpret_cast<const EntityHandle *>(chunks[chunk]->data);
                const std::size_t count = ChunkEntityCount(chunk);
                out.insert(out.end(), handles, handles + count);
            }
        }

        template <typename TComponent>
        [[nodiscard]] TComponent *Column(const std::size_t chunkIndex)
        {
            const std::size_t id = ComponentRegistry::Id<TComponent>();
            return layout.HasComponent(id) ? reinterpret_cast<TComponent *>(ColumnData(chunkIndex, id)) : nullptr;
        }

        template <typename TComponent>
        [[nodiscard]] TComponent *Get(const EntitySlot &slot)
        {
            assert(slot.row < ChunkEntityCount(slot.chunkIndex) && "Archetype does not have this component");
            TComponent *column = Column<TComponent>(slot.chunkIndex);
            return column ? column + slot.row : nullptr;
        }

        template <typename TComponent>
        void SetComponent(const EntitySlot &slot, const TComponent &value)
        {
            TComponent *component = Get<TComponent>(slot);
            assert(component && "archetype does not have this component");
            std::construct_at(component, value);
        }

        // Appends an entity with uninitialized component data. Fill it with SetComponent.
        EntitySlot AddEntity(const EntityHandle &handle)
        {
            if (chunks.empty() || lastChunkCount == layout.EntitiesPerChunk())
            {
                chunks.emplace_back(new Chunk);
                lastChunkCount = 0;
            }

            const std::size_t row = lastChunkCount++;
            std::construct_at(Handles(*chunks.back()) + row, handle);
            return { chunks.size() - 1, row };
        }

        std::optional<EntityHandle> RemoveEntity(const EntitySlot &slot)
        {
            assert(!chunks.empty() && slot.chunkIndex < chunks.size());
            Chunk &last = *chunks.back();
            const std::size_t lastRow = lastChunkCount - 1;
            std::optional<EntityHandle> moved;

            if (slot.chunkIndex != chunks.size() - 1 || slot.row != lastRow)
            {
                Chunk &target = *chunks[slot.chunkIndex];
                assert(slot.row < ChunkEntityCount(slot.chunkIndex));

                moved = Handles(last)[lastRow];
                Handles(target)[slot.row] = *moved;

                for (const ArchetypeLayout::Column &column : layout.Columns())
                {
                    const ComponentInfo &component = column.component;
                    component.moveConstruct(
                        target.data + column.offset + slot.row * component.size,
                        last.data + column.offset + lastRow * component.size);
                }
            }

            for (const ArchetypeLayout::Column &column : layout.Columns())
            {
                const ComponentInfo &component = column.component;
                component.destroy(last.data + column.offset + lastRow * component.size);
            }

            if (lastRow == 0)
            {
                chunks.pop_back();
                lastChunkCount = layout.EntitiesPerChunk() * !chunks.empty();
            }
            else
                lastChunkCount = lastRow;

            return moved;
        }

        template <typename... Ts, typename TCallback> requires ForEachCallback<TCallback, Ts...>
        void ForEach(TCallback &&callback)
        {
            if (!layout.HasComponents<Ts...>())
                return;

            for (std::size_t chunk = 0; chunk < ChunkCount(); ++chunk)
            {
                const EntityHandle *handles = Handles(*chunks[chunk]);
                const std::tuple<Ts *...> columns{ Column<Ts>(chunk)... };
                const std::size_t count = ChunkEntityCount(chunk);
                for (std::size_t i = 0; i < count; ++i)
                {
                    if constexpr (std::is_invocable_v<TCallback &, const EntityHandle &, Ts &...>)
                        std::apply([&](Ts *...column) { callback(handles[i], column[i]...); }, columns);
                    else
                        std::apply([&](Ts *...column) { callback(column[i]...); }, columns);
                }
            }
        }
    };

    class World
    {
        struct Record { UInt32 generation = 0; std::size_t archetype = 0; EntitySlot slot{}; };

        std::vector<std::unique_ptr<Archetype>> archetypes; // [0] is the empty archetype
        std::map<std::vector<std::size_t>, std::size_t> archetypeOf;
        std::vector<Record> records;
        std::vector<UInt32> freeIndices;

        static std::byte *Data(Archetype &a, const EntitySlot &slot, const std::size_t id)
        {
            return a.ColumnData(slot.chunkIndex, id) + slot.row * a.Layout().ColumnOf(id).component.size;
        }

        static std::vector<std::size_t> IdsOf(const Archetype &a)
        {
            std::vector<std::size_t> ids;
            for (const auto &column : a.Layout().Columns())
                ids.push_back(column.component.id);
            return ids;
        }

        std::size_t ArchetypeFor(std::vector<std::size_t> ids)
        {
            std::ranges::sort(ids);
            const auto [first, last] = std::ranges::unique(ids);
            ids.erase(first, last);

            const auto [it, inserted] = archetypeOf.try_emplace(ids, archetypes.size());
            if (inserted)
                archetypes.push_back(std::make_unique<Archetype>(ids));
            return it->second;
        }

        // Moves an entity to another archetype, carrying over the components both have.
        void Move(const EntityHandle &handle, const std::size_t destination)
        {
            Record &record = records[handle.index];
            Archetype &from = *archetypes[record.archetype];
            Archetype &to = *archetypes[destination];

            const EntitySlot slot = to.AddEntity(handle);
            for (const auto &column : from.Layout().Columns())
            {
                const std::size_t id = column.component.id;
                if (to.Layout().HasComponent(id))
                    column.component.moveConstruct(Data(to, slot, id), Data(from, record.slot, id));
            }

            if (const auto moved = from.RemoveEntity(record.slot))
                records[moved->index].slot = record.slot;

            record.archetype = destination;
            record.slot = slot;
        }

    public:
        World() { ArchetypeFor({}); }

        [[nodiscard]] bool IsAlive(const EntityHandle &handle) const noexcept
        {
            return handle.index < records.size() &&
                records[handle.index].generation == handle.generation;
        }

        [[nodiscard]] std::vector<EntityHandle> GetAliveEntities() const
        {
            std::vector<EntityHandle> entities;
            std::size_t count = 0;
            for (const auto &archetype : archetypes)
                count += archetype->EntityCount();
            entities.reserve(count);

            for (const auto &archetype : archetypes)
                archetype->AppendEntityHandles(entities);
            return entities;
        }

        EntityHandle Create()
        {
            UInt32 index;
            if (freeIndices.empty()) { index = static_cast<UInt32>(records.size()); records.emplace_back(); }
            else { index = freeIndices.back(); freeIndices.pop_back(); }

            Record &record = records[index];
            const EntityHandle handle{ index, record.generation };
            record.archetype = 0;
            record.slot = archetypes[0]->AddEntity(handle);
            return handle;
        }

        void Destroy(const EntityHandle &handle)
        {
            if (!IsAlive(handle)) return;

            Record &record = records[handle.index];
            if (const auto moved = archetypes[record.archetype]->RemoveEntity(record.slot))
                records[moved->index].slot = record.slot;

            ++record.generation;
            freeIndices.push_back(handle.index);
        }

        void AddComponent(const EntityHandle &handle, const std::size_t id, const void *data)
        {
            if (!IsAlive(handle)) return;

            Record &record = records[handle.index];
            if (!archetypes[record.archetype]->Layout().HasComponent(id))
            {
                std::vector<std::size_t> ids = IdsOf(*archetypes[record.archetype]);
                ids.push_back(id);
                Move(handle, ArchetypeFor(std::move(ids)));
            }

            Archetype &a = *archetypes[record.archetype];
            const ComponentInfo &component = a.Layout().ColumnOf(id).component;
            component.copyConstruct(Data(a, record.slot, id), data);
        }

        void RemoveComponent(const EntityHandle &handle, const std::size_t id)
        {
            if (!IsAlive(handle)) return;

            const Archetype &a = *archetypes[records[handle.index].archetype];
            if (!a.Layout().HasComponent(id))
                return;

            std::vector<std::size_t> ids = IdsOf(a);
            std::erase(ids, id);
            Move(handle, ArchetypeFor(std::move(ids)));
        }

        template <typename... Ts>
        void Add(const EntityHandle &handle, const Ts &...values) { (AddComponent(handle, ComponentRegistry::Register<Ts>(), &values), ...); }

        template <typename T>
        void Remove(const EntityHandle &handle) { RemoveComponent(handle, ComponentRegistry::Id<T>()); }

        template <typename T>
        [[nodiscard]] T *Get(const EntityHandle &handle)
        {
            if (!IsAlive(handle)) return nullptr;
            const Record &record = records[handle.index];
            return archetypes[record.archetype]->Get<T>(record.slot);
        }

        [[nodiscard]] std::optional<std::vector<std::size_t>> GetComponentIds(const EntityHandle &handle) const
        {
            if (!IsAlive(handle))
                return std::nullopt;

            const Record &record = records[handle.index];
            std::vector<std::size_t> ids;
            for (const ArchetypeLayout::Column &column : archetypes[record.archetype]->Layout().Columns())
                ids.push_back(column.component.id);
            return ids;
        }

        // Don't create, destroy or add/remove components inside callback.
        template <typename... Ts, typename TCallback> requires ForEachCallback<TCallback, Ts...>
        void ForEach(TCallback &&callback)
        {
            for (auto &archetype : archetypes)
                archetype->ForEach<Ts...>(callback);
        }
    };
} // namespace Engine::ECS::Archetypes
