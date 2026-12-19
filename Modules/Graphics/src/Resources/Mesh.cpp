#include "Mesh.h"

#include "Graphics.h"
#include "LogHandler.h"

#include <cstddef>
#include <limits>
#include <utility>
#include <cinttypes>
#include <cmath>

Graphics::MeshResource::MeshResource(const MeshData &data)
{
    if (!CreateMeshBuffers(GetResourceHandle<ResourceType::VertexArray>(),
            GetResourceHandle<ResourceType::VertexBuffer>(),
            GetResourceHandle<ResourceType::IndexBuffer>(), data.vertices, data.indices))
        LOG_ERROR("Failed to allocate mesh buffers.\n");
}

Graphics::Mesh::Mesh(const std::vector<Vertex> &vertices, const std::vector<UInt32> &indices)
    : vertices(vertices), indices(indices) { }

Graphics::Mesh::Mesh(std::vector<Vertex> &&vertices, std::vector<UInt32> &&indices)
    : vertices(std::move(vertices)), indices(std::move(indices)) { }


Graphics::ResourceHandle<Graphics::ResourceType::VertexArray> Graphics::CreateVertexArray()
{
    LOG_SCOPE;

    ResourceHandle<ResourceType::VertexArray> vertexArray = INVALID_HANDLE;
    glGenVertexArrays(1, &vertexArray);
    if (vertexArray == INVALID_HANDLE)
    {
        LOG_ERROR("Cannot create vertex array: failed to allocate handle.\n");
        return INVALID_HANDLE;
    }

    return vertexArray;
}

Graphics::ResourceHandle<Graphics::ResourceType::VertexBuffer> Graphics::CreateVertexBuffer(
    const std::vector<Vertex> &vertices)
{
    LOG_SCOPE;

    if (vertices.empty())
    {
        LOG_ERROR("Cannot create vertex buffer: no vertices were provided.\n");
        return INVALID_HANDLE;
    }

    const std::size_t maxBufferSize = static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max());
    if (vertices.size() > maxBufferSize / sizeof(Vertex))
    {
        LOG_ERROR("Cannot create vertex buffer: vertex data exceeds the supported size limit.\n");
        return INVALID_HANDLE;
    }

    ResourceHandle<ResourceType::VertexBuffer> vertexBuffer = INVALID_HANDLE;
    glGenBuffers(1, &vertexBuffer);
    if (vertexBuffer == INVALID_HANDLE)
    {
        LOG_ERROR("Cannot create vertex buffer: failed to allocate handle.\n");
        return INVALID_HANDLE;
    }

    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return vertexBuffer;
}

Graphics::ResourceHandle<Graphics::ResourceType::IndexBuffer> Graphics::CreateIndexBuffer(
    const std::vector<UInt32> &indices)
{
    LOG_SCOPE;

    if (indices.empty())
        return INVALID_HANDLE;

    const std::size_t maxBufferSize = static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max());
    if (indices.size() > maxBufferSize / sizeof(UInt32))
    {
        LOG_ERROR("Cannot create index buffer: index data exceeds the supported size limit.\n");
        return INVALID_HANDLE;
    }

    ResourceHandle<ResourceType::IndexBuffer> indexBuffer = INVALID_HANDLE;
    glGenBuffers(1, &indexBuffer);
    if (indexBuffer == INVALID_HANDLE)
    {
        LOG_ERROR("Cannot create index buffer: failed to allocate handle.\n");
        return INVALID_HANDLE;
    }

    glBindBuffer(GL_ARRAY_BUFFER, indexBuffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(UInt32)),
        indices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return indexBuffer;
}

bool Graphics::CreateMeshBuffers(ResourceHandle<ResourceType::VertexArray> &outVertexArray,
    ResourceHandle<ResourceType::VertexBuffer> &outVertexBuffer, ResourceHandle<ResourceType::IndexBuffer> &outIndexBuffer,
    const std::vector<Vertex> &vertices, const std::vector<UInt32> &indices)
{
    LOG_SCOPE;

    if (outVertexArray != INVALID_HANDLE || outVertexBuffer != INVALID_HANDLE ||
        outIndexBuffer != INVALID_HANDLE)
    {
        LOG_ERROR("Cannot create mesh buffers: output handles are already initialized.\n");
        return false;
    }

    if (vertices.empty())
    {
        LOG_ERROR("Cannot create mesh buffers: no vertices were provided.\n");
        return false;
    }

    const std::size_t maxVertexStride = static_cast<std::size_t>(std::numeric_limits<GLsizei>::max());
    if (sizeof(Vertex) > maxVertexStride)
    {
        LOG_ERROR("Cannot create mesh buffers: vertex stride exceeds the supported limit.\n");
        return false;
    }

    for (std::size_t i = 0; i < indices.size(); ++i)
        if (indices[i] >= vertices.size())
        {
            LOG_ERROR("Cannot create mesh buffers: index %" PRIu32 " at position %zu is outside the vertex range.\n",
                indices[i], i);
            return false;
        }

    const auto releaseAllocatedBuffers = [&]()
    {
        if (outVertexArray != INVALID_HANDLE)
            glDeleteVertexArrays(1, &outVertexArray);
        if (outIndexBuffer != INVALID_HANDLE)
            glDeleteBuffers(1, &outIndexBuffer);
        if (outVertexBuffer != INVALID_HANDLE)
            glDeleteBuffers(1, &outVertexBuffer);

        outVertexArray = INVALID_HANDLE;
        outVertexBuffer = INVALID_HANDLE;
        outIndexBuffer = INVALID_HANDLE;

        return false;
    };

    if ((outVertexArray = CreateVertexArray()) == INVALID_HANDLE) return releaseAllocatedBuffers();
    if ((outVertexBuffer = CreateVertexBuffer(vertices)) == INVALID_HANDLE) return releaseAllocatedBuffers();
    if (!indices.empty() && (outIndexBuffer = CreateIndexBuffer(indices)) == INVALID_HANDLE) return releaseAllocatedBuffers();

    glBindVertexArray(outVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, outVertexBuffer);
    if (outIndexBuffer != INVALID_HANDLE)
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, outIndexBuffer);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
        reinterpret_cast<const void *>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
        reinterpret_cast<const void *>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
        reinterpret_cast<const void *>(offsetof(Vertex, UV)));
    glEnableVertexAttribArray(2);

    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(Vertex)),
        reinterpret_cast<const void *>(offsetof(Vertex, color)));
    glEnableVertexAttribArray(3);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return true;
}