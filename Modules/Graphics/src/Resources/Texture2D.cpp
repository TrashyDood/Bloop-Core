#include "Texture2D.h"

#include "LogHandler.h"

#include <limits>

namespace
{
    bool GetMagnificationFilter(const Graphics::TextureFilterMode filterMode, GLenum &magnificationFilter)
    {
        switch (filterMode)
        {
            case Graphics::TextureFilterMode::Nearest:
            case Graphics::TextureFilterMode::NearestMipmapNearest:
            case Graphics::TextureFilterMode::NearestMipmapLinear:
                magnificationFilter = GL_NEAREST;
                return true;
            case Graphics::TextureFilterMode::Linear:
            case Graphics::TextureFilterMode::LinearMipmapNearest:
            case Graphics::TextureFilterMode::LinearMipmapLinear:
                magnificationFilter = GL_LINEAR;
                return true;
            default:
                return false;
        }
    }
}


Graphics::Texture2DResource::Texture2DResource(const TextureData &data)
    : ResourceOwner(CreateGLTexture2D(data)) { }

void Graphics::Texture2DResource::Bind(const GLenum textureUnit) const
{
    glActiveTexture(textureUnit);
    Graphics::ResourceOwner<Graphics::ResourceType::Texture>::Bind();
}

bool Graphics::Texture2DResource::SetFilterMode(const TextureFilterMode filterMode) const
{
    GLenum magnificationFilter = GL_LINEAR;
    if (!GetMagnificationFilter(filterMode, magnificationFilter))
    {
        LOG_ERROR("Cannot set texture filter: invalid filter mode.\n");
        return false;
    }

    return WithBoundTexture([filterMode, magnificationFilter]
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(filterMode));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(magnificationFilter));
        return true;
    });
}

bool Graphics::Texture2DResource::SetWrapMode(const TextureWrapMode wrapMode) const
{
    return WithBoundTexture([wrapMode]
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLint>(wrapMode));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLint>(wrapMode));
        return true;
    });
}

bool Graphics::Texture2DResource::UpdateRegion(const UInt32 x, const UInt32 y, const UInt32 width,
    const UInt32 height, const std::vector<UInt8> &pixels) const
{
    const std::size_t maxSize = std::numeric_limits<std::size_t>::max();
    if (width == 0 || height == 0 || width > maxSize / 4)
    {
        LOG_ERROR("Cannot update texture: invalid region dimensions.\n");
        return false;
    }

    const std::size_t rowSize = static_cast<std::size_t>(width) * 4;
    if (height > maxSize / rowSize || pixels.size() != rowSize * height)
    {
        LOG_ERROR("Cannot update texture: pixel data size does not match the region.\n");
        return false;
    }

    return WithBoundTexture([x, y, width, height, &pixels]
    {
        GLint textureWidth = 0;
        GLint textureHeight = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &textureWidth);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &textureHeight);

        if (textureWidth < 0 || textureHeight < 0 ||
            x > static_cast<UInt32>(textureWidth) || y > static_cast<UInt32>(textureHeight) ||
            width > static_cast<UInt32>(textureWidth) - x ||
            height > static_cast<UInt32>(textureHeight) - y)
        {
            LOG_ERROR("Cannot update texture: region exceeds texture dimensions.\n");
            return false;
        }

        glTexSubImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(x), static_cast<GLint>(y),
            static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        return true;
    });
}

bool Graphics::Texture2DResource::GenerateMipmaps() const
{
    return WithBoundTexture([]
    {
        glGenerateMipmap(GL_TEXTURE_2D);
        return true;
    });
}

Graphics::Texture2D::Texture2D(const TextureData &data) : Texture2DResource(data) { }

Graphics::ResourceHandle<Graphics::ResourceType::Texture> Graphics::CreateGLTexture2D(const TextureData &textureData)
{
    LOG_SCOPE;

    if (textureData.pixels.empty())
    {
        LOG_ERROR("Cannot create texture: pixel data is empty.\n");
        return INVALID_HANDLE;
    }

    GLenum magnificationFilter = GL_LINEAR;
    if (!GetMagnificationFilter(textureData.filterMode, magnificationFilter))
    {
        LOG_ERROR("Cannot create texture: invalid filter mode.\n");
        return INVALID_HANDLE;
    }

    // Calculate the pixel width and height based on the aspect ratio and pixel count
    const float aspect = static_cast<float>(textureData.width) / static_cast<float>(textureData.height);
    const UInt32 pixelWidth = std::roundf(std::sqrt(static_cast<float>(textureData.pixels.size()) / 4.0f * aspect));
    const UInt32 pixelHeight = std::roundf(static_cast<float>(pixelWidth) / aspect);

    if (aspect <= 0 || pixelWidth < 1 || pixelHeight < 1)
    {
        LOG_ERROR("Cannot create texture: invalid dimensions.\n");
        return INVALID_HANDLE;
    }

    GLint maxTextureSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    if (pixelWidth > maxTextureSize || pixelHeight > maxTextureSize)
    {
        LOG_ERROR("Cannot create texture: dimensions exceed the texture size limit.\n");
        return INVALID_HANDLE;
    }

    ResourceHandle<ResourceType::Texture> texture = INVALID_HANDLE;
    glGenTextures(1, &texture);
    if (texture == INVALID_HANDLE)
    {
        LOG_ERROR("Cannot create texture: failed to allocate texture.\n");
        return INVALID_HANDLE;
    }

    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLint>(textureData.wrapMode));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLint>(textureData.wrapMode));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(textureData.filterMode));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(magnificationFilter));
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(textureData.format), textureData.width, textureData.height, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, textureData.pixels.data());

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}
