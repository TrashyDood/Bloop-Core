#ifndef ENGINE_TEXTURE2D
#define ENGINE_TEXTURE2D

#include "Graphics.h"
#include "ResourceOwner.h"

#include <vector>

namespace Graphics
{
    enum class TextureFormat : GLenum
    {
        RGBA8       = GL_RGBA8,
        RGB8        = GL_RGB8,
        RGBA16F     = GL_RGBA16F,
        RGB16F      = GL_RGB16F,
        RGBA32F     = GL_RGBA32F,
        RGB32F      = GL_RGB32F
    };

    enum class TextureFilterMode : GLenum
    {
        Nearest                 = GL_NEAREST,
        Linear                  = GL_LINEAR,
        NearestMipmapNearest    = GL_NEAREST_MIPMAP_NEAREST,
        LinearMipmapNearest     = GL_LINEAR_MIPMAP_NEAREST,
        NearestMipmapLinear     = GL_NEAREST_MIPMAP_LINEAR,
        LinearMipmapLinear      = GL_LINEAR_MIPMAP_LINEAR
    };

    enum class TextureWrapMode : GLenum
    {
        Repeat              = GL_REPEAT,
        MirroredRepeat      = GL_MIRRORED_REPEAT,
        ClampToEdge         = GL_CLAMP_TO_EDGE,
        ClampToBorder       = GL_CLAMP_TO_BORDER
    };

    struct TextureData
    {
        std::vector<UInt8> pixels{};
        UInt32 width                        = 0;
        UInt32 height                       = 0;
        TextureWrapMode wrapMode            = TextureWrapMode::Repeat;
        TextureFilterMode filterMode        = TextureFilterMode::Linear;
        TextureFormat format                = TextureFormat::RGBA8;
    };

    class Texture2DResource : public ResourceOwner<ResourceType::Texture>
    {
        template <typename TOperation>
        [[nodiscard]] bool WithBoundTexture(TOperation operation) const
        {
            if (!IsValid()) return false;

            GLint previousBinding = 0;
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousBinding);
            glBindTexture(GL_TEXTURE_2D, GetResourceHandle());
            const bool succeeded = operation();
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousBinding));
            return succeeded;
        }

    public:
        using ResourceOwner<ResourceType::Texture>::Bind;

        Texture2DResource() = default;
        explicit Texture2DResource(const TextureData & data);

        Texture2DResource(Texture2DResource &&other) noexcept = default;
        Texture2DResource &operator=(Texture2DResource &&other) noexcept = default;
        Texture2DResource(const Texture2DResource &) = delete;
        Texture2DResource &operator=(const Texture2DResource &) = delete;

        void Bind(GLenum textureUnit = GL_TEXTURE0) const;
        [[nodiscard]] bool SetFilterMode(TextureFilterMode filterMode) const;
        [[nodiscard]] bool SetWrapMode(TextureWrapMode wrapMode) const;
        [[nodiscard]] bool GenerateMipmaps() const;
        [[nodiscard]] bool UpdateRegion(UInt32 x, UInt32 y, UInt32 width, UInt32 height,
            const std::vector<UInt8> &pixels) const;
    };

    class Texture2D : public Texture2DResource
    {
    public:
        Texture2D() = default;
        explicit Texture2D(const TextureData & data);

        Texture2D(Texture2D &&other) noexcept = default;
        Texture2D &operator=(Texture2D &&other) noexcept = default;
        Texture2D(const Texture2D &) = delete;
        Texture2D &operator=(const Texture2D &) = delete;
    };

    [[nodiscard]] ResourceHandle<ResourceType::Texture> CreateGLTexture2D(const TextureData &textureData);
}
#endif