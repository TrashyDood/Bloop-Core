#include "ECS.h"

namespace Engine::ECS::Archetypes
{
    std::size_t ComponentRegistry::RegisterComponent(const std::size_t size, const std::size_t alignment,
        void (*copyConstruct)(void *, const void *),
        void (*moveConstruct)(void *, void *),
        void (*destroy)(void *))
    {
        std::unique_lock lock(registryMutex);
        assert(registryCount < Capacity);
        const std::size_t id = registryCount;
        registry[id] = {id, size, alignment, copyConstruct, moveConstruct, destroy};
        ++registryCount;
        return id;
    }
} // namespace Engine::ECS::Archetypes
