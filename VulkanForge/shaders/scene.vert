#version 450

layout(binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 projection;
    vec4 cameraPosition;
} ubo;

layout(push_constant) uniform ObjectData {
    mat4 model;
    uint materialIndex;
} objectData;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec4 inTangent;
layout(location = 3) in vec3 inColor;
layout(location = 4) in vec2 inUv;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 fragUv;
layout(location = 2) out vec3 fragWorldNormal;
layout(location = 3) out vec3 fragWorldPosition;
layout(location = 4) flat out uint fragMaterialIndex;
layout(location = 5) out mat3 fragTBN;

void main() {
    vec4 worldPosition = objectData.model * vec4(inPosition, 1.0);
    mat3 normalMatrix = transpose(inverse(mat3(objectData.model)));
    vec3 worldNormal = normalize(normalMatrix * inNormal);
    vec3 worldTangent = normalize(normalMatrix * inTangent.xyz);
    worldTangent = normalize(worldTangent - dot(worldTangent, worldNormal) * worldNormal);
    vec3 worldBitangent = normalize(cross(worldNormal, worldTangent) * inTangent.w);

    gl_Position = ubo.projection * ubo.view * worldPosition;
    fragColor = inColor;
    fragUv = inUv;
    fragWorldNormal = worldNormal;
    fragWorldPosition = worldPosition.xyz;
    fragMaterialIndex = objectData.materialIndex;
    fragTBN = mat3(worldTangent, worldBitangent, worldNormal);
}
