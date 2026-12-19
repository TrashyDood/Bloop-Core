#ifndef ENGINE_MESH
#define ENGINE_MESH

#include "Shared.h"
#include "Graphics.h"
#include "ResourceOwner.h"

#include <glad/gl.h>
#include <vector>

namespace Graphics
{
    struct Vertex
    {
        Vec3f position{};
        Vec3f normal{};
        Vec2f UV{};
        Color4f color = Colors::White;
    };

    struct MeshData { std::vector<Vertex> vertices{}; std::vector<UInt32> indices{}; };

    class MeshResource : public ResourceOwner<ResourceType::VertexArray, ResourceType::VertexBuffer, ResourceType::IndexBuffer>
    {
    public:
        [[nodiscard]] bool IsValid() const noexcept override
        {
            return GetResourceHandle<ResourceType::VertexArray>() != INVALID_HANDLE &&
                GetResourceHandle<ResourceType::VertexBuffer>() != INVALID_HANDLE;
        }

        MeshResource() = default;
        explicit MeshResource(const MeshData &data);
        ~MeshResource() override = default;

        MeshResource(MeshResource &&other) noexcept = default;
        MeshResource &operator=(MeshResource &&other) noexcept = default;
        MeshResource(const MeshResource &) = delete;
        MeshResource &operator=(const MeshResource &) = delete;
    };

    // Represents a mesh, managing its vertex array, vertex buffer, and index buffer.
    class Mesh
    {
        MeshResource resource;
        std::vector<Vertex> vertices;
        std::vector<UInt32> indices;

    public:
        [[nodiscard]] const std::vector<Vertex> &GetVertices() const    { return vertices; }
        [[nodiscard]] const std::vector<UInt32> &GetIndices() const     { return indices; }
        [[nodiscard]] bool IsInitialized() const noexcept               { return resource.IsValid(); }

        explicit Mesh(const std::vector<Vertex> &vertices, const std::vector<UInt32> &indices = {});
        explicit Mesh(std::vector<Vertex> &&vertices, std::vector<UInt32> &&indices = {});

        Mesh(Mesh &&other) noexcept = default;
        Mesh &operator=(Mesh &&other) noexcept = default;
        Mesh(const Mesh &) = delete;
        Mesh &operator=(const Mesh &) = delete;
    };

    [[nodiscard]] ResourceHandle<ResourceType::VertexArray> CreateVertexArray();
    [[nodiscard]] ResourceHandle<ResourceType::VertexBuffer> CreateVertexBuffer(const std::vector<Vertex> &vertices);
    [[nodiscard]] ResourceHandle<ResourceType::IndexBuffer> CreateIndexBuffer(const std::vector<UInt32> &indices);

    [[nodiscard]]
    bool CreateMeshBuffers(ResourceHandle<ResourceType::VertexArray> &outVertexArray,
        ResourceHandle<ResourceType::VertexBuffer> &outVertexBuffer, ResourceHandle<ResourceType::IndexBuffer> &outIndexBuffer,
        const std::vector<Vertex> &vertices, const std::vector<UInt32> &indices);
}
#endif