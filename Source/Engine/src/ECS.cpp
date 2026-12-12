#include "ECS.h"

namespace Engine::ECS::Archetypes
{
    std::size_t ComponentRegistry::RegisterComponent(const std::size_t size, const std::size_t alignment)
    {
        const std::unique_lock lock(registryMutex);
        const std::size_t id = registry.size();
        registry.emplace_back(ComponentInfo{id, size, alignment});
        return id;
    }

    bool ComponentRegistry::ValidId(const std::size_t id)
    {
        const std::shared_lock lock(registryMutex);
        return id < registry.size();
    }

    std::optional<ComponentInfo> ComponentRegistry::GetComponentInfo(const std::size_t id)
    {
        const std::shared_lock lock(registryMutex);
        if (id >= registry.size())
            return std::nullopt;
        return registry[id];
    }
} // namespace Engine::ECS::Archetypes
