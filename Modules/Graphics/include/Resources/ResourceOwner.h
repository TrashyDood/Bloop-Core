#pragma once

#include "LogHandler.h"
#include "Graphics.h"
#include "ResourceManagement.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace Graphics
{
#pragma region RESOURCE OWNER
    template <ResourceType... T> requires ResourceOwnerTypes<T...>
    class ResourceOwner
    {
        inline static constexpr std::array<ResourceType, sizeof...(T)> ResourceTypes{T...};
        std::array<Handle, sizeof...(T)> resourceHandles{};

        static consteval std::size_t GetResourceIndex(ResourceType type)
        {
            for (std::size_t i = 0; i < ResourceTypes.size(); ++i)
                if (ResourceTypes[i] == type) return i;

            return ResourceTypes.size();
        }

        [[nodiscard]] bool HasResources() const noexcept
        {
            return std::any_of(resourceHandles.begin(), resourceHandles.end(),
                [](Handle handle) { return handle != INVALID_HANDLE; });
        }

        template <std::size_t... I>
        void DeleteResources(std::index_sequence<I...>) noexcept { (DeleteResource<ResourceTypes[I]>(resourceHandles[I]), ...); }

        template <std::size_t... I>
        [[nodiscard]] bool AreResourcesBound(std::index_sequence<I...>) const noexcept
        {
            return HasResources() &&
                ((resourceHandles[I] == INVALID_HANDLE || IsResourceBound<ResourceTypes[I]>(resourceHandles[I])) && ...);
        }

        template <std::size_t... I>
        [[nodiscard]] bool BindResources(std::index_sequence<I...>) const noexcept
        {
            if constexpr (BindableResourceTypes<ResourceTypes[I]...>)
            {
                bool bound = true;
                ((bound = (resourceHandles[I] == INVALID_HANDLE ||
                    BindResource<ResourceTypes[I]>(resourceHandles[I])) && bound), ...);
                return bound;
            }
            else
                return false;
        }

        template <std::size_t... I>
        [[nodiscard]] bool UnbindResources(std::index_sequence<I...>) const noexcept
        {
            if constexpr (BindableResourceTypes<ResourceTypes[I]...>)
            {
                bool unbound = true;
                ((unbound = (resourceHandles[sizeof...(T) - 1 - I] == INVALID_HANDLE ||
                    UnbindResource<ResourceTypes[sizeof...(T) - 1 - I]>(
                        resourceHandles[sizeof...(T) - 1 - I])) && unbound), ...);
                return unbound;
            }
            else
                return false;
        }

    protected:
        template <ResourceType Type> requires OwnedResourceType<Type, T...>
        [[nodiscard]] Handle &GetResourceHandle() noexcept { return resourceHandles[GetResourceIndex(Type)]; }

        template <ResourceType Type> requires OwnedResourceType<Type, T...>
        [[nodiscard]] const Handle &GetResourceHandle() const noexcept { return resourceHandles[GetResourceIndex(Type)];}

        [[nodiscard]] Handle &GetResourceHandle() noexcept requires(sizeof...(T) == 1) { return resourceHandles[0]; }
        [[nodiscard]] const Handle &GetResourceHandle() const noexcept requires(sizeof...(T) == 1) { return resourceHandles[0]; }

        [[nodiscard]] operator Handle() noexcept requires(sizeof...(T) == 1) { return GetResourceHandle(); }
        [[nodiscard]] operator Handle() const noexcept requires(sizeof...(T) == 1) { return GetResourceHandle(); }

        [[nodiscard]] bool IsBound() const { return AreResourcesBound(std::make_index_sequence<sizeof...(T)>{}); }
        bool Bind() const { return IsValid() && BindResources(std::make_index_sequence<sizeof...(T)>{}); }
        bool Unbind() const { return IsValid() && UnbindResources(std::make_index_sequence<sizeof...(T)>{}); }

        void ReleaseResources() noexcept
        {
            if (HasResources()) (void)UnbindResources(std::make_index_sequence<sizeof...(T)>{});
            DeleteResources(std::make_index_sequence<sizeof...(T)>{});
        }

    public:
        [[nodiscard]] virtual bool IsValid() const noexcept
        {
            return std::all_of(resourceHandles.begin(), resourceHandles.end(),
                [](Handle handle) { return handle != INVALID_HANDLE; });
        }

        [[nodiscard]] operator bool() const noexcept { return IsValid(); }

        ResourceOwner() = default;
        explicit ResourceOwner(ResourceHandle<T>... handles) noexcept : resourceHandles{handles...} { }
        virtual ~ResourceOwner() { ReleaseResources(); }

        ResourceOwner(ResourceOwner &&other) noexcept
            : resourceHandles(std::exchange(other.resourceHandles, std::array<Handle, sizeof...(T)>{})) { }

        ResourceOwner &operator=(ResourceOwner &&other) noexcept
        {
            if (this != &other)
            {
                if (HasResources()) ReleaseResources();
                resourceHandles = std::exchange(other.resourceHandles, std::array<Handle, sizeof...(T)>{});
            }

            return *this;
        }

        ResourceOwner(const ResourceOwner &) = delete;
        ResourceOwner &operator=(const ResourceOwner &) = delete;
    };
#pragma endregion
} // namespace Graphics
