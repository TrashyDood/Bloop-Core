#pragma once

#include "Engine.h"
#include "Shared.h"
#include "TemplateUtils.h"
#include "Bitset.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <type_traits>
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
    struct ComponentInfo { std::size_t id, size, alignment; };
    struct alignas(ChunkAlignment) Chunk { alignas(ChunkAlignment) std::byte data[ChunkByteSize]; };

    // Rounds offset up to the next multiple of alignment (alignment must be a power of two).
    [[nodiscard]] constexpr std::size_t AlignUp(const std::size_t offset, const std::size_t alignment) noexcept
    {
        return (offset + alignment - 1) & ~(alignment - 1);
    }

    class ComponentRegistry
    {
        inline static std::vector<ComponentInfo> registry{};
        inline static std::shared_mutex registryMutex{};

        static std::size_t RegisterComponent(const std::size_t size, const std::size_t alignment);

    public:
        ComponentRegistry() = delete;

        [[nodiscard]] static bool ValidId(const std::size_t id);
        [[nodiscard]] static std::optional<ComponentInfo> GetComponentInfo(const std::size_t id);

        template <typename T>
        static std::size_t Id()
        {
            using U = std::remove_cvref_t<T>;
            static const std::size_t id = RegisterComponent(sizeof(U), alignof(U));
            return id;
        }
    };

    // Immutable description of how entities are packed into a chunk (structure of arrays).
    class ArchetypeLayout
    {
    public:
        struct Column { std::size_t size, alignment, offset; };

        explicit ArchetypeLayout(std::vector<std::size_t> componentIds)
        {
            std::ranges::sort(componentIds);
            const auto [dupFirst, dupLast] = std::ranges::unique(componentIds);
            componentIds.erase(dupFirst, dupLast);

            columns.reserve(componentIds.size());
            for (const std::size_t id : componentIds)
            {
                const std::optional<ComponentInfo> info = ComponentRegistry::GetComponentInfo(id);
                assert(info && "unregistered component id");
                columns.push_back({ info->size, info->alignment, 0 });
                flags.Set(id);
            }

            // Sparse id -> column lookup. Ids are sorted, so the last one is the largest.
            columnOfId.assign(componentIds.empty() ? 0 : componentIds.back() + 1, NoColumn);
            for (std::size_t i = 0; i < componentIds.size(); ++i)
                columnOfId[componentIds[i]] = static_cast<std::uint32_t>(i);

            ComputeOffsets();
            assert(entitiesPerChunk > 0 && "a single entity does not fit in a chunk");
        }

        [[nodiscard]] std::size_t EntitiesPerChunk() const noexcept { return entitiesPerChunk; }
        [[nodiscard]] std::size_t ComponentCount() const noexcept { return columns.size(); }
        [[nodiscard]] const std::vector<Column> &Columns() const noexcept { return columns; }
        [[nodiscard]] bool HasComponent(const std::size_t componentId) const noexcept { return flags[componentId]; }

        template <typename... TComponents>
        [[nodiscard]] bool HasComponents() const noexcept { return (HasComponent(ComponentRegistry::Id<TComponents>()) && ...); }

        // Only valid if HasComponent(componentId).
        [[nodiscard]] const Column &ColumnOf(const std::size_t componentId) const noexcept
        {
            assert(HasComponent(componentId));
            return columns[columnOfId[componentId]];
        }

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
                bytesPerEntity += column.size;

            for (std::size_t capacity = ChunkByteSize / bytesPerEntity; capacity > 0; --capacity)
            {
                std::size_t offset = capacity * sizeof(EntityHandle);
                for (Column &column : columns)
                {
                    offset = AlignUp(offset, column.alignment);
                    column.offset = offset;
                    offset += capacity * column.size;
                }

                if (offset <= ChunkByteSize)
                {
                    entitiesPerChunk = capacity;
                    return;
                }
            }
        }
    };

    // Owns its layout and the chunks that hold the entity data.
    class Archetype
    {
        ArchetypeLayout layout;
        std::vector<std::unique_ptr<Chunk>> chunks;
        std::size_t lastChunkCount = 0; // every chunk before the last is full

        [[nodiscard]] static EntityHandle *Handles(Chunk &chunk) noexcept { return reinterpret_cast<EntityHandle *>(chunk.data); }

        template <typename T>
        static constexpr void Assert()
        {
            static_assert(std::is_trivially_copyable_v<T>, "components are relocated with memcpy");
            static_assert(alignof(T) <= ChunkAlignment, "component alignment exceeds chunk alignment");
            static_assert(sizeof(T) <= ChunkByteSize, "component larger than a chunk");
        }

    public:
        explicit Archetype(std::vector<std::size_t> componentIds) : layout(std::move(componentIds)) {}

        [[nodiscard]] const ArchetypeLayout &Layout() const noexcept { return layout; }
        [[nodiscard]] std::size_t ChunkCount() const noexcept { return chunks.size(); }
        [[nodiscard]] std::size_t EntityCount() const noexcept { return (chunks.size() - !chunks.empty()) * layout.EntitiesPerChunk() + lastChunkCount; }
        [[nodiscard]] std::size_t ChunkEntityCount(const std::size_t chunkIndex) const noexcept { return chunkIndex + 1 == chunks.size() ? lastChunkCount : layout.EntitiesPerChunk(); }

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

        // Base pointer of a component column in a chunk, for tight per-chunk loops. Null if the
        // archetype lacks the component. Rows [0, ChunkEntityCount(chunkIndex)) are valid.
        template <typename TComponent>
        [[nodiscard]] TComponent *Column(const std::size_t chunkIndex)
        {
            Assert<TComponent>();
            const std::size_t componentId = ComponentRegistry::Id<TComponent>();
            if (!layout.HasComponent(componentId))
                return nullptr;
            return reinterpret_cast<TComponent *>(chunks[chunkIndex]->data + layout.ColumnOf(componentId).offset);
        }

        template <typename TComponent>
        [[nodiscard]] TComponent *Get(const EntitySlot &slot)
        {
            assert(slot.row < ChunkEntityCount(slot.chunkIndex));
            TComponent *column = Column<TComponent>(slot.chunkIndex);
            return column ? column + slot.row : nullptr;
        }

        template <typename TComponent>
        void SetComponent(const EntitySlot &slot, const TComponent &value)
        {
            Assert<TComponent>();

            TComponent *component = Get<TComponent>(slot);
            assert(component && "archetype does not have this component");
            std::construct_at(component, value);
        }

        // Swap-removes the entity. Returns the entity that moved into the freed slot, if any,
        // so the caller can update that entity's slot.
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
                    std::memcpy(target.data + column.offset + slot.row * column.size,
                        last.data + column.offset + lastRow * column.size, column.size);
                }
            }

            if (lastRow == 0)
            {
                chunks.pop_back();
                lastChunkCount = chunks.empty() ? 0 : layout.EntitiesPerChunk();
            }
            else
                lastChunkCount = lastRow;

            return moved;
        }
    };
} // namespace Engine::ECS::Archetypes
