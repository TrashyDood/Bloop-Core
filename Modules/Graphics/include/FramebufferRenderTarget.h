#pragma once

#include "RenderTarget.h"

namespace Graphics
{
    class FramebufferRenderTarget final : public RenderTarget
    {
        GenericResourceHandle framebuffer = 0;
        GenericResourceHandle colorTexture = 0;
        GenericResourceHandle depthStencil = 0;
        Int32 width = 0;
        Int32 height = 0;

    public:
        FramebufferRenderTarget() = default;
        ~FramebufferRenderTarget() override;
        FramebufferRenderTarget(const FramebufferRenderTarget &) = delete;
        FramebufferRenderTarget &operator=(const FramebufferRenderTarget &) = delete;

        [[nodiscard]] bool IsInitialized() const noexcept { return framebuffer != 0; }
        bool Resize(Int32 width, Int32 height);
        void Shutdown() noexcept;

        [[nodiscard]] bool Bind() const override;
        [[nodiscard]] Vec2i GetSize() const override { return {width, height}; }
        [[nodiscard]] std::optional<GenericResourceHandle> GetColorTexture() const noexcept override;
    };
}
