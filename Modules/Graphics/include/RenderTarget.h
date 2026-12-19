#pragma once

#include "Graphics.h"

#include <optional>

namespace Graphics
{
    class RenderTarget
    {
    public:
        virtual ~RenderTarget() = default;

        [[nodiscard]] virtual bool Bind() const = 0;
        [[nodiscard]] virtual Vec2i GetSize() const = 0;
        [[nodiscard]] virtual std::optional<GenericResourceHandle> GetColorTexture() const noexcept = 0;
    };
}
