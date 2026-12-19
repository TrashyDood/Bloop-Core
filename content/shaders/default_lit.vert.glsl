#version 430 core

layout(location = 0) in vec3 vertex_position;
layout(location = 1) in vec3 vertex_normal;
layout(location = 2) in vec2 vertex_uv;
layout(location = 3) in vec4 vertex_color;

layout(location = 0) uniform mat4 modelMatrix;
layout(location = 4) uniform mat4 viewMatrix;
layout(location = 8) uniform mat4 projectionMatrix;

out vec4 fragment_color;
out vec3 fragment_normal;
out vec2 fragment_uv;

void main()
{
    fragment_uv = vertex_uv;
    fragment_color = vertex_color;

    vec3 transformedNormal = transpose(inverse(mat3(modelMatrix))) * vertex_normal;
    fragment_normal = normalize(transformedNormal);

    gl_Position = projectionMatrix * viewMatrix * modelMatrix * vec4(vertex_position, 1.0);
}
