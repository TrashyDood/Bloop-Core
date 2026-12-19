#include "Shader.h"

#include "LogHandler.h"

#include <glm/gtc/type_ptr.hpp>

#pragma region SHADER RESOURCE
Graphics::ShaderResource::ShaderResource(const ShaderData &data)
    : ResourceOwner<ResourceType::ShaderProgram>(CreateGLShaderProgram(data.sources.data(), data.sources.size())) { }
#pragma endregion

Graphics::Shader::Shader(const ShaderData &data) : resource(data) { }

#pragma region GL FUNCTIONS
Graphics::ResourceHandle<Graphics::ResourceType::Shader> Graphics::CompileGLShader(
    const ShaderType type, const char *source)
{
    LOG_SCOPE;

    if (source == nullptr)
    {
        LOG_ERROR("Cannot compile shader: source is null.\n");
        return INVALID_HANDLE;
    }

    ResourceHandle<ResourceType::Shader> shader = glCreateShader(static_cast<GLuint>(type));
    if (shader == INVALID_HANDLE)
    {
        LOG_ERROR("Cannot compile shader: failed to allocate shader.\n");
        return INVALID_HANDLE;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

    if (compiled == GL_FALSE)
    {
        char log[512]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        LOG_ERROR("Shader compiler error: %s\n", log);
        glDeleteShader(shader);
        return INVALID_HANDLE;
    }

    return shader;
}

Graphics::ResourceHandle<Graphics::ResourceType::ShaderProgram> Graphics::LinkGLShaders(
    const ResourceHandle<ResourceType::Shader> *shaders, const std::size_t shadersCount)
{
    LOG_SCOPE;

    if (shaders == nullptr || shadersCount == 0)
    {
        LOG_ERROR("Cannot link shader program: no shader handles provided.\n");
        return INVALID_HANDLE;
    }

    for (std::size_t i = 0; i < shadersCount; ++i)
        if (shaders[i] == 0)
        {
            LOG_ERROR("Cannot link shader program: shader handle at index %zu is invalid.\n", i);
            return INVALID_HANDLE;
        }

    ResourceHandle<ResourceType::ShaderProgram> shaderProgram = glCreateProgram();
    if (shaderProgram == INVALID_HANDLE)
    {
        LOG_ERROR("Cannot link shader program: failed to allocate program.\n");
        return INVALID_HANDLE;
    }

    for (std::size_t i = 0; i < shadersCount; ++i)
        glAttachShader(shaderProgram, shaders[i]);

    glLinkProgram(shaderProgram);

    GLint linked = GL_FALSE;
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &linked);

    for (std::size_t i = 0; i < shadersCount; ++i)
        glDetachShader(shaderProgram, shaders[i]);

    if (linked == GL_FALSE)
    {
        char log[512]{};
        glGetProgramInfoLog(shaderProgram, sizeof(log), nullptr, log);
        LOG_ERROR("Shader linker output: %s\n", log);
        glDeleteProgram(shaderProgram);
        return INVALID_HANDLE;
    }

    return shaderProgram;
}

Graphics::ResourceHandle<Graphics::ResourceType::ShaderProgram> Graphics::CreateGLShaderProgram(
    const ShaderSource *sources, const std::size_t sourcesCount)
{
    LOG_SCOPE;

    if (sources == nullptr || sourcesCount == 0)
    {
        LOG_ERROR("Cannot create shader program: no shader sources provided.\n");
        return INVALID_HANDLE;
    }

    std::vector<ResourceHandle<ResourceType::Shader>> shaders(sourcesCount, 0);

    for (std::size_t i = 0; i < sourcesCount; ++i)
    {
        const std::string *source = &sources[i].source;
        shaders[i] = CompileGLShader(sources[i].type, source->c_str());
        if (shaders[i] == INVALID_HANDLE)
        {
            LOG_ERROR("Cannot create shader program: failed to compile at %s shader stage.\n",
                ShaderType2String(static_cast<ShaderType>(sources[i].type)));
            for (const ResourceHandle<ResourceType::Shader> shader : shaders)
                if (shader != 0)
                    glDeleteShader(shader);
            return INVALID_HANDLE;
        }
    }

    const ResourceHandle<ResourceType::ShaderProgram> program = LinkGLShaders(shaders.data(), shaders.size());
    if (program == INVALID_HANDLE)
        LOG_ERROR("Cannot create shader program: failed to link shaders.\n");

    for (const ResourceHandle<ResourceType::Shader> shader : shaders)
        glDeleteShader(shader);

    return program;
}
#pragma endregion
