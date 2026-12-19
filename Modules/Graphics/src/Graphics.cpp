#include "Graphics.h"
#include "LogHandler.h"

void Graphics::CheckGLErrors()
{
    LOG_SCOPE;

    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError())
        LOG_ERROR("OpenGL error: 0x%X\n", error);
}