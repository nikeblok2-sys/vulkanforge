#version 450

struct Material {
    vec4 albedoFactor;
    vec4 emissiveFactor;
    vec4 shading;
};

layout(binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 projection;
    vec4 cameraPosition;
} ubo;

layout(binding = 1) uniform MaterialBufferObject {
    Material materials[32];
    vec4 lightDirection;
    vec4 lightRadiance;
    vec4 environment;
} materialBuffer;

layout(binding = 2) uniform sampler2D texSampler;
layout(binding = 3) uniform sampler2D normalSampler;
layout(binding = 5) uniform samplerCube irradianceSampler;
layout(binding = 6) uniform samplerCube prefilteredSampler;
layout(binding = 7) uniform sampler2D brdfLutSampler;

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragUv;
layout(location = 2) in vec3 fragWorldNormal;
layout(location = 3) in vec3 fragWorldPosition;
layout(location = 4) flat in uint fragMaterialIndex;
layout(location = 5) in mat3 fragTBN;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float denominator = (NdotH2 * (a2 - 1.0) + 1.0);
    denominator = PI * denominator * denominator;
    return a2 / max(denominator, 0.0001);
}

float geometrySchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    float denominator = NdotV * (1.0 - k) + k;
    return NdotV / max(denominator, 0.0001);
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float ggxV = geometrySchlickGGX(max(dot(N, V), 0.0), roughness);
    float ggxL = geometrySchlickGGX(max(dot(N, L), 0.0), roughness);
    return ggxV * ggxL;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 fresnelSchlickRoughness(float cosTheta, vec3 F0, float roughness) {
    return F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 acesToneMap(vec3 color) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

void main() {
    Material material = materialBuffer.materials[fragMaterialIndex];
    vec3 tangentNormal = texture(normalSampler, fragUv).xyz * 2.0 - 1.0;
    vec3 mappedNormal = normalize(fragTBN * tangentNormal);
    vec3 N = normalize(mix(fragWorldNormal, mappedNormal, 0.85));
    vec3 V = normalize(ubo.cameraPosition.xyz - fragWorldPosition);
    vec3 L = normalize(materialBuffer.lightDirection.xyz);
    vec3 H = normalize(V + L);

    vec3 baseColor = fragColor * material.albedoFactor.rgb;
    vec3 texturedColor = texture(texSampler, fragUv).rgb;
    vec3 albedo = mix(baseColor, baseColor * texturedColor, material.shading.z);

    float metallic = clamp(material.shading.x, 0.0, 1.0);
    float roughness = clamp(material.shading.y, 0.04, 1.0);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    float NDF = distributionGGX(N, H, roughness);
    float G = geometrySmith(N, V, L, roughness);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3 numerator = NDF * G * F;
    float denominator = max(4.0 * NdotV * NdotL, 0.0001);
    vec3 specular = numerator / denominator;

    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
    vec3 diffuse = kD * albedo / PI;

    vec3 radiance = materialBuffer.lightRadiance.rgb * materialBuffer.lightRadiance.a;
    vec3 directLighting = (diffuse + specular) * radiance * NdotL;

    vec3 F_ambient = fresnelSchlickRoughness(NdotV, F0, roughness);
    vec3 irradiance = texture(irradianceSampler, N).rgb;
    vec3 ambientDiffuse = irradiance * albedo * kD;
    vec3 reflection = reflect(-V, N);
    const float maxReflectionLod = 4.0;
    vec3 prefilteredColor = textureLod(prefilteredSampler, reflection, roughness * maxReflectionLod).rgb;
    vec2 envBrdf = texture(brdfLutSampler, vec2(NdotV, roughness)).rg;
    vec3 ambientSpecular = prefilteredColor * (F_ambient * envBrdf.x + envBrdf.y);
    ambientDiffuse *= materialBuffer.environment.rgb * materialBuffer.environment.a;
    ambientSpecular *= materialBuffer.environment.rgb * materialBuffer.environment.a;
    vec3 ambient = ambientDiffuse + ambientSpecular;

    vec3 emissive = material.emissiveFactor.rgb;
    vec3 color = ambient + directLighting + emissive;
    color = acesToneMap(color);
    color = pow(color, vec3(1.0 / 2.2));

    outColor = vec4(color, material.albedoFactor.a);
}
