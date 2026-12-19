#pragma once

#include "Graphics.h"

#include <array>
#include <cstddef>

namespace Graphics
{
    enum class ResourceType : UInt8
    {
        VertexArray     = 0,
        VertexBuffer    = 1,
        IndexBuffer     = 2,
        Shader          = 3,
        ShaderProgram   = 4,
        Texture         = 5,
    };

    template <ResourceType T>
    concept ValidResourceType = T == ResourceType::VertexArray || T == ResourceType::VertexBuffer ||
        T == ResourceType::IndexBuffer || T == ResourceType::Shader ||
        T == ResourceType::ShaderProgram || T == ResourceType::Texture;

    template <ResourceType T>
    concept BindableResourceType = ValidResourceType<T> && T != ResourceType::Shader;

    template <ResourceType... T>
    consteval bool AreUniqueResourceTypes()
    {
        constexpr std::array<ResourceType, sizeof...(T)> types{T...};
        for (std::size_t i = 0; i < types.size(); ++i)
            for (std::size_t j = i + 1; j < types.size(); ++j)
                if (types[i] == types[j]) return false;

        return true;
    }

    template <ResourceType... T>
    concept ValidResourceTypes = (ValidResourceType<T> && ...);

    template <ResourceType... T>
    concept BindableResourceTypes = (BindableResourceType<T> && ...);

    template <ResourceType... T>
    concept ResourceOwnerTypes = sizeof...(T) > 0 && ValidResourceTypes<T...> && AreUniqueResourceTypes<T...>();

    template <ResourceType Type, ResourceType... T>
    concept OwnedResourceType = ((Type == T) || ...);

    template <ResourceType T> requires ValidResourceType<T>
    using ResourceHandle = Handle;

    
    template <ResourceType T> requires ValidResourceType<T>
    inline void DeleteResource(ResourceHandle<T> &handle) noexcept
    {
        if (handle == INVALID_HANDLE) return;

        if constexpr (T == ResourceType::VertexArray)
            glDeleteVertexArrays(1, &handle);
        else if constexpr (T == ResourceType::VertexBuffer || T == ResourceType::IndexBuffer)
            glDeleteBuffers(1, &handle);
        else if constexpr (T == ResourceType::Shader)
            glDeleteShader(handle);
        else if constexpr (T == ResourceType::ShaderProgram)
            glDeleteProgram(handle);
        else if constexpr (T == ResourceType::Texture)
            glDeleteTextures(1, &handle);

        handle = INVALID_HANDLE;
    }

    template <ResourceType... T> requires ValidResourceTypes<T...>
    inline void DeleteResources(ResourceHandle<T>&... handles) noexcept { (DeleteResource<T>(handles), ...); }


    template <ResourceType T> requires BindableResourceType<T>
    inline bool BindResource(const ResourceHandle<T> handle) noexcept
    {
        if (handle == INVALID_HANDLE) return false;

        if constexpr (T == ResourceType::VertexArray)
            glBindVertexArray(handle);
        else if constexpr (T == ResourceType::VertexBuffer)
            glBindBuffer(GL_ARRAY_BUFFER, handle);
        else if constexpr (T == ResourceType::IndexBuffer)
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, handle);
        else if constexpr (T == ResourceType::ShaderProgram)
            glUseProgram(handle);
        else if constexpr (T == ResourceType::Texture)
            glBindTexture(GL_TEXTURE_2D, handle);

        return true;
    }

    template <ResourceType... T> requires BindableResourceTypes<T...>
    inline bool BindResources(const ResourceHandle<T>... handles) noexcept
    {
        bool bound = true;
        ((bound = BindResource<T>(handles) && bound), ...);
        return bound;
    }


    template <ResourceType T> requires ValidResourceType<T>
    inline bool IsResourceBound(const ResourceHandle<T> handle) noexcept
    {
        if (handle == INVALID_HANDLE) return false;
        if constexpr (T == ResourceType::Shader) return false;
        else
        {
            GLint boundHandle = 0;

            if constexpr (T == ResourceType::VertexArray)
                glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &boundHandle);
            else if constexpr (T == ResourceType::VertexBuffer)
                glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &boundHandle);
            else if constexpr (T == ResourceType::IndexBuffer)
                glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &boundHandle);
            else if constexpr (T == ResourceType::ShaderProgram)
                glGetIntegerv(GL_CURRENT_PROGRAM, &boundHandle);
            else if constexpr (T == ResourceType::Texture)
                glGetIntegerv(GL_TEXTURE_BINDING_2D, &boundHandle);

            return static_cast<Handle>(boundHandle) == handle;
        }
    }

    template <ResourceType... T> requires ValidResourceTypes<T...>
    inline bool AreResourcesBound(const ResourceHandle<T>... handles) noexcept
    {
        return (IsResourceBound<T>(handles) && ...);
    }


    template <ResourceType T> requires BindableResourceType<T>
    inline bool UnbindResource(const ResourceHandle<T> handle) noexcept
    {
        if (handle == INVALID_HANDLE) return false;
        if (!IsResourceBound<T>(handle)) return true;

        if constexpr (T == ResourceType::VertexArray)
            glBindVertexArray(INVALID_HANDLE);
        else if constexpr (T == ResourceType::VertexBuffer)
            glBindBuffer(GL_ARRAY_BUFFER, INVALID_HANDLE);
        else if constexpr (T == ResourceType::IndexBuffer)
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, INVALID_HANDLE);
        else if constexpr (T == ResourceType::ShaderProgram)
            glUseProgram(INVALID_HANDLE);
        else if constexpr (T == ResourceType::Texture)
            glBindTexture(GL_TEXTURE_2D, INVALID_HANDLE);

        return true;
    }

    template <ResourceType... T> requires BindableResourceTypes<T...>
    inline bool UnbindResources(const ResourceHandle<T>... handles) noexcept
    {
        bool unbound = true;
        ((unbound = UnbindResource<T>(handles) && unbound), ...);
        return unbound;
    }


    inline bool DeleteResource(const ResourceType type, Handle &handle) noexcept
    {
        switch (type)
        {
            case ResourceType::VertexArray:   DeleteResource<ResourceType::VertexArray>(handle); return true;
            case ResourceType::VertexBuffer:  DeleteResource<ResourceType::VertexBuffer>(handle); return true;
            case ResourceType::IndexBuffer:   DeleteResource<ResourceType::IndexBuffer>(handle); return true;
            case ResourceType::Shader:        DeleteResource<ResourceType::Shader>(handle); return true;
            case ResourceType::ShaderProgram: DeleteResource<ResourceType::ShaderProgram>(handle); return true;
            case ResourceType::Texture:       DeleteResource<ResourceType::Texture>(handle); return true;
            default: return false;
        }
    }

    inline bool BindResource(const ResourceType type, const Handle handle) noexcept
    {
        switch (type)
        {
            case ResourceType::VertexArray:   return BindResource<ResourceType::VertexArray>(handle);
            case ResourceType::VertexBuffer:  return BindResource<ResourceType::VertexBuffer>(handle);
            case ResourceType::IndexBuffer:   return BindResource<ResourceType::IndexBuffer>(handle);
            case ResourceType::ShaderProgram: return BindResource<ResourceType::ShaderProgram>(handle);
            case ResourceType::Texture:       return BindResource<ResourceType::Texture>(handle);
            case ResourceType::Shader:
            default: return false;
        }
    }

    inline bool IsResourceBound(const ResourceType type, const Handle handle) noexcept
    {
        switch (type)
        {
            case ResourceType::VertexArray:   return IsResourceBound<ResourceType::VertexArray>(handle);
            case ResourceType::VertexBuffer:  return IsResourceBound<ResourceType::VertexBuffer>(handle);
            case ResourceType::IndexBuffer:   return IsResourceBound<ResourceType::IndexBuffer>(handle);
            case ResourceType::Shader:        return false;
            case ResourceType::ShaderProgram: return IsResourceBound<ResourceType::ShaderProgram>(handle);
            case ResourceType::Texture:       return IsResourceBound<ResourceType::Texture>(handle);
            default: return false;
        }
    }

    inline bool UnbindResource(const ResourceType type, const Handle handle) noexcept
    {
        switch (type)
        {
            case ResourceType::VertexArray:   return UnbindResource<ResourceType::VertexArray>(handle);
            case ResourceType::VertexBuffer:  return UnbindResource<ResourceType::VertexBuffer>(handle);
            case ResourceType::IndexBuffer:   return UnbindResource<ResourceType::IndexBuffer>(handle);
            case ResourceType::ShaderProgram: return UnbindResource<ResourceType::ShaderProgram>(handle);
            case ResourceType::Texture:       return UnbindResource<ResourceType::Texture>(handle);
            case ResourceType::Shader:
            default: return false;
        }
    }
} // namespace Graphics
