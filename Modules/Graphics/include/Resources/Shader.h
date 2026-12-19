#ifndef ENGINE_SHADER
#define ENGINE_SHADER

#include "Graphics.h"
#include "Shared.h"
#include "ResourceOwner.h"

#include <glm/gtc/type_ptr.hpp>
#include <string_view>
#include <type_traits>

namespace Graphics
{
    enum class ShaderType : GLenum
    {
        Unknown             = 0,
        VertexShader        = GL_VERTEX_SHADER,
        FragmentShader      = GL_FRAGMENT_SHADER,
        GeometryShader      = GL_GEOMETRY_SHADER
    };

    enum class ShaderMemberCategory : UInt8
    {
        Uniform = 0,
        Attribute = 1
    };

    inline constexpr const char *ShaderType2String(ShaderType type)
    {
        switch (type)
        {
            case ShaderType::VertexShader: return "vertex";
            case ShaderType::FragmentShader: return "fragment";
            case ShaderType::GeometryShader: return "geometry";
            default: return "unknown";
        }
    }

    inline constexpr ShaderType String2ShaderType(std::string_view type)
    {
        if (type == ".vert" || type == ".vs" || type == ".vertex" ||
            type == "vertex" || type == "vert" || type == "vs")
            return ShaderType::VertexShader;
        if (type == ".frag" || type == ".fs" || type == ".fragment" ||
            type == "fragment" || type == "frag" || type == "fs")
            return ShaderType::FragmentShader;
        if (type == ".geom" || type == ".gs" || type == ".geometry" ||
            type == "geometry" || type == "geom" || type == "gs")
            return ShaderType::GeometryShader;
        return ShaderType::Unknown;
    }

    template <ShaderMemberCategory T>
    using ShaderMember = GLint;

    struct ShaderSource { std::string source; ShaderType type; };
    
    struct ShaderData
    {
        std::vector<ShaderSource> sources{};
    };

    class ShaderResource : public ResourceOwner<ResourceType::ShaderProgram>
    {
    public:
        ShaderResource() = default;
        explicit ShaderResource(const ShaderData &data);

        ShaderResource(ShaderResource &&other) noexcept = default;
        ShaderResource &operator=(ShaderResource &&other) noexcept = default;
        ShaderResource(const ShaderResource &) = delete;
        ShaderResource &operator=(const ShaderResource &) = delete;

        template <ShaderMemberCategory T>
        [[nodiscard]] ShaderMember<T> GetMemberHandle(const char *name) const
        {
            if (!IsValid()) return INVALID_LOCATION;
            if constexpr (T == ShaderMemberCategory::Uniform) return glGetUniformLocation(GetResourceHandle(), name);
            else if constexpr (T == ShaderMemberCategory::Attribute) return glGetAttribLocation(GetResourceHandle(), name);
            else return INVALID_LOCATION;
        }

        bool SetUniformValue(const char *name, const auto &value)
        {
            const ShaderMember<ShaderMemberCategory::Uniform> handle = GetMemberHandle<ShaderMemberCategory::Uniform>(name);
            if (handle == INVALID_LOCATION) return false;

            if constexpr (std::is_same_v<decltype(value), Int32>) glUniform1i(handle, value);
            else if constexpr (std::is_same_v<decltype(value), float>) glUniform1f(handle, value);
            else if constexpr (std::is_same_v<decltype(value), Vec2f>) glUniform2fv(handle, 1, glm::value_ptr(value));
            else if constexpr (std::is_same_v<decltype(value), Vec3f>) glUniform3fv(handle, 1, glm::value_ptr(value));
            else if constexpr (std::is_same_v<decltype(value), Vec4f>) glUniform4fv(handle, 1, glm::value_ptr(value));
            else if constexpr (std::is_same_v<decltype(value), Mat4f>) glUniformMatrix4fv(handle, 1, GL_FALSE, glm::value_ptr(value));
            else return false;

            return true;
        }
    };

    class Shader
    {
    private:
        ShaderResource resource;

    public:
        Shader() = default;
        explicit Shader(const ShaderData &data);

        Shader(Shader &&other) noexcept = default;
        Shader &operator=(Shader &&other) noexcept = default;
        Shader(const Shader &) = delete;
        Shader &operator=(const Shader &) = delete;

    };

    [[nodiscard]] ResourceHandle<ResourceType::Shader> CompileGLShader(const ShaderType type, const char *source);
    [[nodiscard]] ResourceHandle<ResourceType::ShaderProgram> LinkGLShaders(
        const ResourceHandle<ResourceType::Shader> *shaders, const std::size_t shadersCount);
    [[nodiscard]] ResourceHandle<ResourceType::ShaderProgram> CreateGLShaderProgram(
        const ShaderSource *sources, const std::size_t sourcesCount);
}
#endif