#pragma once

#include "Shared.h"

#include <glad/gl.h>

namespace Graphics
{
    using Handle   = GLuint;
    using Location = GLint;

    inline constexpr Handle INVALID_HANDLE     = 0;
    inline constexpr Location INVALID_LOCATION = -1;

    using GenericResourceHandle = Handle;

    inline constexpr float DEFAULT_ASPECT_RATIO = 16.0f / 9.0f;

    void CheckGLErrors();
}
