#include "FramebufferRenderTarget.h"

#include "LogHandler.h"

Graphics::FramebufferRenderTarget::~FramebufferRenderTarget()
{
    Shutdown();
}

bool Graphics::FramebufferRenderTarget::Resize(const Int32 newWidth, const Int32 newHeight)
{
    if (newWidth <= 0 || newHeight <= 0)
    {
        LOG_ERROR("Cannot resize framebuffer render target to non-positive dimensions (%d x %d).\n",
            newWidth, newHeight);
        return false;
    }

    if (IsInitialized() && width == newWidth && height == newHeight)
        return true;

    GLint maxTextureSize = 0;
    GLint maxRenderbufferSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderbufferSize);
    if (newWidth > maxTextureSize || newHeight > maxTextureSize ||
        newWidth > maxRenderbufferSize || newHeight > maxRenderbufferSize)
    {
        LOG_ERROR("Cannot resize framebuffer render target beyond device limits "
            "(texture %d x %d, renderbuffer %d x %d).\n",
            maxTextureSize, maxTextureSize, maxRenderbufferSize, maxRenderbufferSize);
        return false;
    }

    GLint previousFramebuffer = 0;
    GLint previousTexture = 0;
    GLint previousRenderbuffer = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &previousRenderbuffer);

    ResourceHandle newFramebuffer = 0;
    ResourceHandle newColorTexture = 0;
    ResourceHandle newDepthStencil = 0;
    glGenFramebuffers(1, &newFramebuffer);
    glGenTextures(1, &newColorTexture);
    glGenRenderbuffers(1, &newDepthStencil);

    GLenum framebufferStatus = 0;
    const bool resourcesAllocated =
        newFramebuffer != 0 && newColorTexture != 0 && newDepthStencil != 0;
    if (resourcesAllocated)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, newFramebuffer);

        glBindTexture(GL_TEXTURE_2D, newColorTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, newWidth, newHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, newColorTexture, 0);

        glBindRenderbuffer(GL_RENDERBUFFER, newDepthStencil);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, newWidth, newHeight);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, newDepthStencil);

        framebufferStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glBindRenderbuffer(GL_RENDERBUFFER, static_cast<GLuint>(previousRenderbuffer));

    if (!resourcesAllocated || framebufferStatus != GL_FRAMEBUFFER_COMPLETE)
    {
        if (newDepthStencil != 0)
            glDeleteRenderbuffers(1, &newDepthStencil);
        if (newColorTexture != 0)
            glDeleteTextures(1, &newColorTexture);
        if (newFramebuffer != 0)
            glDeleteFramebuffers(1, &newFramebuffer);

        if (!resourcesAllocated)
            LOG_ERROR("Failed to allocate framebuffer render target resources.\n");
        else
            LOG_ERROR("Framebuffer render target is incomplete (status 0x%X).\n",
                static_cast<unsigned int>(framebufferStatus));
        return false;
    }

    const bool wasBound = framebuffer != 0 &&
        static_cast<ResourceHandle>(previousFramebuffer) == framebuffer;
    const bool colorTextureWasBound = colorTexture != 0 &&
        static_cast<ResourceHandle>(previousTexture) == colorTexture;
    const bool depthStencilWasBound = depthStencil != 0 &&
        static_cast<ResourceHandle>(previousRenderbuffer) == depthStencil;
    const ResourceHandle oldFramebuffer = framebuffer;
    const ResourceHandle oldColorTexture = colorTexture;
    const ResourceHandle oldDepthStencil = depthStencil;
    framebuffer = newFramebuffer;
    colorTexture = newColorTexture;
    depthStencil = newDepthStencil;
    width = newWidth;
    height = newHeight;

    if (oldDepthStencil != 0)
        glDeleteRenderbuffers(1, &oldDepthStencil);
    if (oldColorTexture != 0)
        glDeleteTextures(1, &oldColorTexture);
    if (oldFramebuffer != 0)
        glDeleteFramebuffers(1, &oldFramebuffer);

    if (wasBound)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glViewport(0, 0, width, height);
    }
    if (colorTextureWasBound)
        glBindTexture(GL_TEXTURE_2D, colorTexture);
    if (depthStencilWasBound)
        glBindRenderbuffer(GL_RENDERBUFFER, depthStencil);

    return true;
}

void Graphics::FramebufferRenderTarget::Shutdown() noexcept
{
    if (depthStencil != 0)
        glDeleteRenderbuffers(1, &depthStencil);
    if (colorTexture != 0)
        glDeleteTextures(1, &colorTexture);
    if (framebuffer != 0)
        glDeleteFramebuffers(1, &framebuffer);

    framebuffer = 0;
    colorTexture = 0;
    depthStencil = 0;
    width = 0;
    height = 0;
}

bool Graphics::FramebufferRenderTarget::Bind() const
{
    if (!IsInitialized())
        return false;

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glViewport(0, 0, width, height);
    return true;
}

std::optional<Graphics::ResourceHandle> Graphics::FramebufferRenderTarget::GetColorTexture() const noexcept
{
    if (colorTexture == 0)
        return std::nullopt;
    return colorTexture;
}
