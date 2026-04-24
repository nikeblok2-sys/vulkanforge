#version 450

layout(location = 0) out vec3 skyDirection;

layout(binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 projection;
    vec4 cameraPosition;
} ubo;

vec2 fullscreenTriangle(uint vertexIndex) {
    vec2 positions[3] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    return positions[vertexIndex];
}

void main() {
    vec2 clip = fullscreenTriangle(gl_VertexIndex);
    gl_Position = vec4(clip, 1.0, 1.0);

    mat4 inverseProjection = inverse(ubo.projection);
    mat4 inverseView = inverse(mat4(mat3(ubo.view)));
    vec4 viewDirection = inverseProjection * vec4(clip, 1.0, 1.0);
    skyDirection = normalize((inverseView * vec4(viewDirection.xyz / viewDirection.w, 0.0)).xyz);
}
