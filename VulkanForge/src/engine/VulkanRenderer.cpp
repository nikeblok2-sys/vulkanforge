#include "VulkanRenderer.h"

#define CGLTF_IMPLEMENTATION
#include <cgltf/cgltf.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include <stdexcept>
#include <unordered_set>

#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace forge {

namespace {
struct LoadedSceneData {
    std::vector<VulkanRenderer::Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<VulkanRenderer::Material> materials;
    std::vector<VulkanRenderer::SceneObject> objects;
};

constexpr std::array<VulkanRenderer::Vertex, 24> kVertices{{
    {{-1.0F, -1.0F,  1.0F}, { 0.0F,  0.0F,  1.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {1.0F, 0.2F, 0.2F}, {0.0F, 1.0F}},
    {{ 1.0F, -1.0F,  1.0F}, { 0.0F,  0.0F,  1.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {1.0F, 0.2F, 0.2F}, {1.0F, 1.0F}},
    {{ 1.0F,  1.0F,  1.0F}, { 0.0F,  0.0F,  1.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {1.0F, 0.2F, 0.2F}, {1.0F, 0.0F}},
    {{-1.0F,  1.0F,  1.0F}, { 0.0F,  0.0F,  1.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {1.0F, 0.2F, 0.2F}, {0.0F, 0.0F}},
    {{-1.0F, -1.0F, -1.0F}, { 0.0F,  0.0F, -1.0F}, {-1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 0.2F}, {1.0F, 1.0F}},
    {{-1.0F,  1.0F, -1.0F}, { 0.0F,  0.0F, -1.0F}, {-1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 0.2F}, {1.0F, 0.0F}},
    {{ 1.0F,  1.0F, -1.0F}, { 0.0F,  0.0F, -1.0F}, {-1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 0.2F}, {0.0F, 0.0F}},
    {{ 1.0F, -1.0F, -1.0F}, { 0.0F,  0.0F, -1.0F}, {-1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 0.2F}, {0.0F, 1.0F}},
    {{-1.0F, -1.0F, -1.0F}, {-1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F, 1.0F,-1.0F}, {0.2F, 0.5F, 1.0F}, {0.0F, 1.0F}},
    {{-1.0F, -1.0F,  1.0F}, {-1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F, 1.0F,-1.0F}, {0.2F, 0.5F, 1.0F}, {1.0F, 1.0F}},
    {{-1.0F,  1.0F,  1.0F}, {-1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F, 1.0F,-1.0F}, {0.2F, 0.5F, 1.0F}, {1.0F, 0.0F}},
    {{-1.0F,  1.0F, -1.0F}, {-1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F, 1.0F,-1.0F}, {0.2F, 0.5F, 1.0F}, {0.0F, 0.0F}},
    {{ 1.0F, -1.0F, -1.0F}, { 1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F,-1.0F, 1.0F}, {1.0F, 0.8F, 0.2F}, {1.0F, 1.0F}},
    {{ 1.0F,  1.0F, -1.0F}, { 1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F,-1.0F, 1.0F}, {1.0F, 0.8F, 0.2F}, {1.0F, 0.0F}},
    {{ 1.0F,  1.0F,  1.0F}, { 1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F,-1.0F, 1.0F}, {1.0F, 0.8F, 0.2F}, {0.0F, 0.0F}},
    {{ 1.0F, -1.0F,  1.0F}, { 1.0F,  0.0F,  0.0F}, { 0.0F, 0.0F,-1.0F, 1.0F}, {1.0F, 0.8F, 0.2F}, {0.0F, 1.0F}},
    {{-1.0F,  1.0F, -1.0F}, { 0.0F,  1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {0.8F, 0.2F, 1.0F}, {0.0F, 1.0F}},
    {{-1.0F,  1.0F,  1.0F}, { 0.0F,  1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {0.8F, 0.2F, 1.0F}, {0.0F, 0.0F}},
    {{ 1.0F,  1.0F,  1.0F}, { 0.0F,  1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {0.8F, 0.2F, 1.0F}, {1.0F, 0.0F}},
    {{ 1.0F,  1.0F, -1.0F}, { 0.0F,  1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F, 1.0F}, {0.8F, 0.2F, 1.0F}, {1.0F, 1.0F}},
    {{-1.0F, -1.0F, -1.0F}, { 0.0F, -1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 1.0F}, {1.0F, 1.0F}},
    {{ 1.0F, -1.0F, -1.0F}, { 0.0F, -1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 1.0F}, {0.0F, 1.0F}},
    {{ 1.0F, -1.0F,  1.0F}, { 0.0F, -1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 1.0F}, {0.0F, 0.0F}},
    {{-1.0F, -1.0F,  1.0F}, { 0.0F, -1.0F,  0.0F}, { 1.0F, 0.0F, 0.0F,-1.0F}, {0.2F, 1.0F, 1.0F}, {1.0F, 0.0F}},
}};

constexpr std::array<uint16_t, 36> kIndices{{
    0, 1, 2, 2, 3, 0,
    4, 5, 6, 6, 7, 4,
    8, 9, 10, 10, 11, 8,
    12, 13, 14, 14, 15, 12,
    16, 17, 18, 18, 19, 16,
    20, 21, 22, 22, 23, 20,
}};

std::vector<unsigned char> generateCheckerTexture(uint32_t width, uint32_t height) {
    std::vector<unsigned char> pixels(width * height * 4);
    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            const bool even = ((x / 32) + (y / 32)) % 2 == 0;
            const size_t index = static_cast<size_t>(y * width + x) * 4;
            pixels[index + 0] = even ? 245 : 45;
            pixels[index + 1] = even ? 170 : 45;
            pixels[index + 2] = even ? 55 : 210;
            pixels[index + 3] = 255;
        }
    }
    return pixels;
}

std::vector<unsigned char> generateNormalTexture(uint32_t width, uint32_t height) {
    std::vector<unsigned char> pixels(width * height * 4);
    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            const float fx = static_cast<float>(x) / static_cast<float>(width);
            const float fy = static_cast<float>(y) / static_cast<float>(height);
            const glm::vec3 normal = glm::normalize(glm::vec3(
                std::sin(fx * 18.0F) * 0.45F,
                std::cos(fy * 22.0F) * 0.45F,
                1.0F
            ));
            const size_t index = static_cast<size_t>(y * width + x) * 4;
            pixels[index + 0] = static_cast<unsigned char>((normal.x * 0.5F + 0.5F) * 255.0F);
            pixels[index + 1] = static_cast<unsigned char>((normal.y * 0.5F + 0.5F) * 255.0F);
            pixels[index + 2] = static_cast<unsigned char>((normal.z * 0.5F + 0.5F) * 255.0F);
            pixels[index + 3] = 255;
        }
    }
    return pixels;
}

void computeTangents(std::vector<forge::VulkanRenderer::Vertex>& vertices, const std::vector<uint32_t>& indices) {
    std::vector<glm::vec3> tangents(vertices.size(), glm::vec3(0.0F));
    std::vector<glm::vec3> bitangents(vertices.size(), glm::vec3(0.0F));

    for (size_t index = 0; index + 2 < indices.size(); index += 3) {
        const uint32_t i0 = indices[index];
        const uint32_t i1 = indices[index + 1];
        const uint32_t i2 = indices[index + 2];

        const glm::vec3 edge1 = vertices[i1].position - vertices[i0].position;
        const glm::vec3 edge2 = vertices[i2].position - vertices[i0].position;
        const glm::vec2 deltaUV1 = vertices[i1].uv - vertices[i0].uv;
        const glm::vec2 deltaUV2 = vertices[i2].uv - vertices[i0].uv;

        const float determinant = deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y;
        if (std::abs(determinant) < 1e-6F) {
            continue;
        }

        const float invDeterminant = 1.0F / determinant;
        const glm::vec3 tangent = (edge1 * deltaUV2.y - edge2 * deltaUV1.y) * invDeterminant;
        const glm::vec3 bitangent = (edge2 * deltaUV1.x - edge1 * deltaUV2.x) * invDeterminant;

        tangents[i0] += tangent;
        tangents[i1] += tangent;
        tangents[i2] += tangent;
        bitangents[i0] += bitangent;
        bitangents[i1] += bitangent;
        bitangents[i2] += bitangent;
    }

    for (size_t index = 0; index < vertices.size(); ++index) {
        const glm::vec3 normal = glm::normalize(vertices[index].normal);
        glm::vec3 tangent = tangents[index];
        if (glm::dot(tangent, tangent) < 1e-6F) {
            tangent = std::abs(normal.z) < 0.999F ? glm::cross(normal, glm::vec3(0.0F, 0.0F, 1.0F))
                                                  : glm::cross(normal, glm::vec3(0.0F, 1.0F, 0.0F));
        }
        tangent = glm::normalize(tangent - normal * glm::dot(normal, tangent));
        const glm::vec3 bitangent = bitangents[index];
        const float handedness = glm::dot(glm::cross(normal, tangent), bitangent) < 0.0F ? -1.0F : 1.0F;
        vertices[index].tangent = glm::vec4(tangent, handedness);
    }
}

glm::vec3 proceduralSky(const glm::vec3& direction) {
    const float up = glm::clamp(direction.y * 0.5F + 0.5F, 0.0F, 1.0F);
    const glm::vec3 zenith(0.16F, 0.32F, 0.72F);
    const glm::vec3 horizon(0.92F, 0.68F, 0.42F);
    const glm::vec3 ground(0.05F, 0.05F, 0.06F);
    glm::vec3 sky = glm::mix(horizon, zenith, std::pow(up, 0.65F));
    sky = glm::mix(ground, sky, glm::smoothstep(-0.18F, 0.08F, direction.y));

    const glm::vec3 sunDirection = glm::normalize(glm::vec3(-0.45F, 0.88F, 0.18F));
    const float sunAmount = std::pow(glm::max(glm::dot(direction, sunDirection), 0.0F), 380.0F);
    const float haloAmount = std::pow(glm::max(glm::dot(direction, sunDirection), 0.0F), 24.0F);
    sky += glm::vec3(12.0F, 10.5F, 8.2F) * sunAmount;
    sky += glm::vec3(1.4F, 0.9F, 0.55F) * haloAmount * 0.4F;
    return sky;
}

glm::vec3 cubemapDirection(uint32_t face, float u, float v) {
    const float x = 2.0F * u - 1.0F;
    const float y = 2.0F * v - 1.0F;
    switch (face) {
    case 0: return glm::normalize(glm::vec3( 1.0F, -y, -x));
    case 1: return glm::normalize(glm::vec3(-1.0F, -y,  x));
    case 2: return glm::normalize(glm::vec3( x,  1.0F,  y));
    case 3: return glm::normalize(glm::vec3( x, -1.0F, -y));
    case 4: return glm::normalize(glm::vec3( x, -y,  1.0F));
    default:return glm::normalize(glm::vec3(-x, -y, -1.0F));
    }
}

glm::vec2 hammersley(uint32_t index, uint32_t count) {
    uint32_t bits = index;
    bits = (bits << 16U) | (bits >> 16U);
    bits = ((bits & 0x55555555U) << 1U) | ((bits & 0xAAAAAAAAU) >> 1U);
    bits = ((bits & 0x33333333U) << 2U) | ((bits & 0xCCCCCCCCU) >> 2U);
    bits = ((bits & 0x0F0F0F0FU) << 4U) | ((bits & 0xF0F0F0F0U) >> 4U);
    bits = ((bits & 0x00FF00FFU) << 8U) | ((bits & 0xFF00FF00U) >> 8U);
    return glm::vec2(static_cast<float>(index) / static_cast<float>(count),
                     static_cast<float>(bits) * 2.3283064365386963e-10F);
}

glm::vec3 importanceSampleGGX(const glm::vec2& xi, const glm::vec3& normal, float roughness) {
    const float a = roughness * roughness;
    const float phi = 2.0F * glm::pi<float>() * xi.x;
    const float cosTheta = std::sqrt((1.0F - xi.y) / (1.0F + (a * a - 1.0F) * xi.y));
    const float sinTheta = std::sqrt(glm::max(1.0F - cosTheta * cosTheta, 0.0F));

    const glm::vec3 halfway(std::cos(phi) * sinTheta, std::sin(phi) * sinTheta, cosTheta);
    const glm::vec3 up = std::abs(normal.z) < 0.999F ? glm::vec3(0.0F, 0.0F, 1.0F) : glm::vec3(1.0F, 0.0F, 0.0F);
    const glm::vec3 tangent = glm::normalize(glm::cross(up, normal));
    const glm::vec3 bitangent = glm::cross(normal, tangent);
    return glm::normalize(tangent * halfway.x + bitangent * halfway.y + normal * halfway.z);
}

glm::vec2 integrateBrdf(float ndotV, float roughness) {
    const glm::vec3 V(std::sqrt(glm::max(1.0F - ndotV * ndotV, 0.0F)), 0.0F, ndotV);
    const glm::vec3 N(0.0F, 0.0F, 1.0F);
    float a = 0.0F;
    float b = 0.0F;
    constexpr uint32_t sampleCount = 128;
    for (uint32_t sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        const glm::vec2 xi = hammersley(sampleIndex, sampleCount);
        const glm::vec3 H = importanceSampleGGX(xi, N, roughness);
        const glm::vec3 L = glm::normalize(2.0F * glm::dot(V, H) * H - V);
        const float ndotL = glm::max(L.z, 0.0F);
        const float ndotH = glm::max(H.z, 0.0F);
        const float vdotH = glm::max(glm::dot(V, H), 0.0F);
        if (ndotL > 0.0F) {
            const float geometry = glm::min(1.0F, glm::min(
                (2.0F * ndotH * ndotV) / glm::max(vdotH, 1e-4F),
                (2.0F * ndotH * ndotL) / glm::max(vdotH, 1e-4F)
            ));
            const float fresnel = std::pow(1.0F - vdotH, 5.0F);
            a += (1.0F - fresnel) * geometry * vdotH / glm::max(ndotH * ndotV, 1e-4F);
            b += fresnel * geometry * vdotH / glm::max(ndotH * ndotV, 1e-4F);
        }
    }
    return glm::vec2(a, b) / static_cast<float>(sampleCount);
}

forge::VulkanRenderer::Material mixMaterial(const forge::VulkanRenderer::Material& a, const forge::VulkanRenderer::Material& b, float factor) {
    forge::VulkanRenderer::Material mixed{};
    mixed.albedoFactor = glm::mix(a.albedoFactor, b.albedoFactor, factor);
    mixed.emissiveFactor = glm::mix(a.emissiveFactor, b.emissiveFactor, factor);
    mixed.metallic = glm::mix(a.metallic, b.metallic, factor);
    mixed.roughness = glm::mix(a.roughness, b.roughness, factor);
    mixed.textureWeight = glm::mix(a.textureWeight, b.textureWeight, factor);
    return mixed;
}

glm::mat4 nodeTransform(const cgltf_node* node) {
    if (node->has_matrix) {
        return glm::make_mat4(node->matrix);
    }

    glm::vec3 translation(0.0F);
    if (node->has_translation) {
        translation = glm::vec3(node->translation[0], node->translation[1], node->translation[2]);
    }

    glm::quat rotation(1.0F, 0.0F, 0.0F, 0.0F);
    if (node->has_rotation) {
        rotation = glm::quat(node->rotation[3], node->rotation[0], node->rotation[1], node->rotation[2]);
    }

    glm::vec3 scale(1.0F);
    if (node->has_scale) {
        scale = glm::vec3(node->scale[0], node->scale[1], node->scale[2]);
    }

    glm::mat4 matrix = glm::translate(glm::mat4(1.0F), translation);
    matrix *= glm::mat4_cast(rotation);
    matrix = glm::scale(matrix, scale);
    return matrix;
}

glm::vec3 readVec3(const cgltf_accessor* accessor, cgltf_size index, const glm::vec3& fallback) {
    float values[4] = {fallback.x, fallback.y, fallback.z, 0.0F};
    if (accessor != nullptr) {
        cgltf_accessor_read_float(accessor, index, values, 3);
    }
    return glm::vec3(values[0], values[1], values[2]);
}

glm::vec2 readVec2(const cgltf_accessor* accessor, cgltf_size index, const glm::vec2& fallback) {
    float values[2] = {fallback.x, fallback.y};
    if (accessor != nullptr) {
        cgltf_accessor_read_float(accessor, index, values, 2);
    }
    return glm::vec2(values[0], values[1]);
}

void loadNodeRecursive(const cgltf_data* data,
                       const cgltf_node* node,
                       const glm::mat4& parentTransform,
                       LoadedSceneData& scene,
                       float& animationSeed) {
    const glm::mat4 worldTransform = parentTransform * nodeTransform(node);

    if (node->mesh != nullptr) {
        for (cgltf_size primitiveIndex = 0; primitiveIndex < node->mesh->primitives_count; ++primitiveIndex) {
            const cgltf_primitive& primitive = node->mesh->primitives[primitiveIndex];
            if (primitive.type != cgltf_primitive_type_triangles) {
                continue;
            }

            const cgltf_accessor* positionAccessor = nullptr;
            const cgltf_accessor* normalAccessor = nullptr;
            const cgltf_accessor* texcoordAccessor = nullptr;
            for (cgltf_size attributeIndex = 0; attributeIndex < primitive.attributes_count; ++attributeIndex) {
                const cgltf_attribute& attribute = primitive.attributes[attributeIndex];
                if (attribute.type == cgltf_attribute_type_position) {
                    positionAccessor = attribute.data;
                } else if (attribute.type == cgltf_attribute_type_normal) {
                    normalAccessor = attribute.data;
                } else if (attribute.type == cgltf_attribute_type_texcoord) {
                    texcoordAccessor = attribute.data;
                }
            }

            if (positionAccessor == nullptr) {
                continue;
            }

            const size_t baseVertex = scene.vertices.size();
            const uint32_t firstIndex = static_cast<uint32_t>(scene.indices.size());

            for (cgltf_size vertexIndex = 0; vertexIndex < positionAccessor->count; ++vertexIndex) {
                VulkanRenderer::Vertex vertex{};
                vertex.position = readVec3(positionAccessor, vertexIndex, glm::vec3(0.0F));
                vertex.normal = glm::normalize(readVec3(normalAccessor, vertexIndex, glm::vec3(0.0F, 1.0F, 0.0F)));
                vertex.color = glm::vec3(1.0F);
                vertex.uv = readVec2(texcoordAccessor, vertexIndex, glm::vec2(0.0F));
                scene.vertices.push_back(vertex);
            }

            if (primitive.indices != nullptr) {
                for (cgltf_size index = 0; index < primitive.indices->count; ++index) {
                    scene.indices.push_back(static_cast<uint32_t>(baseVertex + cgltf_accessor_read_index(primitive.indices, index)));
                }
            } else {
                for (cgltf_size index = 0; index < positionAccessor->count; ++index) {
                    scene.indices.push_back(static_cast<uint32_t>(baseVertex + index));
                }
            }

            uint32_t materialIndex = 0;
            if (primitive.material != nullptr) {
                materialIndex = static_cast<uint32_t>(primitive.material - data->materials);
                materialIndex = std::min<uint32_t>(materialIndex, static_cast<uint32_t>(scene.materials.size() - 1));
            }

            scene.objects.push_back({
                worldTransform,
                0.55F + animationSeed * 0.17F,
                glm::normalize(glm::vec3(0.3F + animationSeed, 1.0F, 0.4F)),
                0.06F + std::fmod(animationSeed, 3.0F) * 0.04F,
                animationSeed * 0.7F,
                materialIndex,
                firstIndex,
                static_cast<uint32_t>(scene.indices.size()) - firstIndex,
                0,
                worldTransform,
            });
            animationSeed += 1.0F;
        }
    }

    for (cgltf_size childIndex = 0; childIndex < node->children_count; ++childIndex) {
        loadNodeRecursive(data, node->children[childIndex], worldTransform, scene, animationSeed);
    }
}

LoadedSceneData loadGltfScene(const std::filesystem::path& path) {
    cgltf_options options{};
    cgltf_data* data = nullptr;
    if (cgltf_parse_file(&options, path.string().c_str(), &data) != cgltf_result_success) {
        throw std::runtime_error("Failed to parse glTF file: " + path.string());
    }

    auto cleanup = [&]() {
        if (data != nullptr) {
            cgltf_free(data);
            data = nullptr;
        }
    };

    if (cgltf_load_buffers(&options, data, path.parent_path().string().c_str()) != cgltf_result_success) {
        cleanup();
        throw std::runtime_error("Failed to load glTF buffers: " + path.string());
    }
    if (cgltf_validate(data) != cgltf_result_success) {
        cleanup();
        throw std::runtime_error("glTF validation failed: " + path.string());
    }

    LoadedSceneData scene;
    scene.materials.reserve(std::min<size_t>(data->materials_count, VulkanRenderer::kMaxMaterialCount));
    for (cgltf_size materialIndex = 0; materialIndex < data->materials_count && materialIndex < VulkanRenderer::kMaxMaterialCount; ++materialIndex) {
        const cgltf_material& material = data->materials[materialIndex];
        VulkanRenderer::Material engineMaterial{};
        if (material.has_pbr_metallic_roughness) {
            const auto& pbr = material.pbr_metallic_roughness;
            engineMaterial.albedoFactor = glm::vec4(
                pbr.base_color_factor[0],
                pbr.base_color_factor[1],
                pbr.base_color_factor[2],
                pbr.base_color_factor[3]
            );
            engineMaterial.metallic = pbr.metallic_factor;
            engineMaterial.roughness = pbr.roughness_factor;
        } else {
            engineMaterial.albedoFactor = glm::vec4(1.0F);
        }
        engineMaterial.emissiveFactor = glm::vec4(
            material.emissive_factor[0],
            material.emissive_factor[1],
            material.emissive_factor[2],
            0.0F
        );
        engineMaterial.textureWeight = 0.0F;
        scene.materials.push_back(engineMaterial);
    }

    if (scene.materials.empty()) {
        scene.materials.push_back({glm::vec4(0.9F, 0.9F, 0.9F, 1.0F), glm::vec4(0.0F), 0.0F, 0.8F, 0.0F, 0.0F});
    }

    const cgltf_scene* gltfScene = data->scene != nullptr ? data->scene : (data->scenes_count > 0 ? &data->scenes[0] : nullptr);
    if (gltfScene == nullptr) {
        cleanup();
        throw std::runtime_error("glTF scene is empty: " + path.string());
    }

    float animationSeed = 0.0F;
    for (cgltf_size nodeIndex = 0; nodeIndex < gltfScene->nodes_count; ++nodeIndex) {
        loadNodeRecursive(data, gltfScene->nodes[nodeIndex], glm::mat4(1.0F), scene, animationSeed);
    }

    cleanup();
    return scene;
}
}  // namespace

VkVertexInputBindingDescription VulkanRenderer::Vertex::bindingDescription() {
    VkVertexInputBindingDescription description{};
    description.binding = 0;
    description.stride = sizeof(Vertex);
    description.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    return description;
}

std::array<VkVertexInputAttributeDescription, 5> VulkanRenderer::Vertex::attributeDescriptions() {
    std::array<VkVertexInputAttributeDescription, 5> descriptions{};
    descriptions[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT, static_cast<uint32_t>(offsetof(Vertex, position))};
    descriptions[1] = {1, 0, VK_FORMAT_R32G32B32_SFLOAT, static_cast<uint32_t>(offsetof(Vertex, normal))};
    descriptions[2] = {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, static_cast<uint32_t>(offsetof(Vertex, tangent))};
    descriptions[3] = {3, 0, VK_FORMAT_R32G32B32_SFLOAT, static_cast<uint32_t>(offsetof(Vertex, color))};
    descriptions[4] = {4, 0, VK_FORMAT_R32G32_SFLOAT, static_cast<uint32_t>(offsetof(Vertex, uv))};
    return descriptions;
}

bool VulkanRenderer::QueueFamilyIndices::isComplete() const {
    return graphicsFamily.has_value() && presentFamily.has_value();
}

void VulkanRenderer::initialize(GLFWwindow* window) {
    m_window = window;
    m_startTime = std::chrono::steady_clock::now();
    m_materialPresets = {{
        {{1.0F, 0.42F, 0.22F, 1.0F}, {0.0F, 0.0F, 0.0F, 0.0F}, 0.92F, 0.18F, 0.35F, 0.0F},
        {{0.14F, 0.78F, 0.92F, 1.0F}, {0.0F, 0.02F, 0.04F, 0.0F}, 0.08F, 0.72F, 0.95F, 0.0F},
        {{0.80F, 0.24F, 1.0F, 1.0F}, {0.12F, 0.03F, 0.22F, 0.0F}, 0.58F, 0.34F, 0.60F, 0.0F},
    }};
    for (uint32_t index = 0; index < kMaxMaterialCount; ++index) {
        m_materialLibrary[index] = m_materialPresets[index % m_materialPresets.size()];
    }
    loadSceneData();

    createInstance();
    createSurface();
    pickPhysicalDevice();
    createLogicalDevice();
    createSwapchain();
    createImageViews();
    createRenderPass();
    createDescriptorSetLayout();
    createGraphicsPipeline();
    createSkyboxPipeline();
    createCommandPool();
    createDepthResources();
    createFramebuffers();
    createTextureImage();
    createTextureImageView();
    createTextureSampler();
    createNormalTextureImage();
    createNormalTextureImageView();
    createNormalTextureSampler();
    createEnvironmentResources();
    createVertexBuffer();
    createIndexBuffer();
    createUniformBuffers();
    createMaterialBuffers();
    createDescriptorPool();
    createDescriptorSets();
    createCommandBuffers();
    createSyncObjects();
    updateScene(0.0F);

    m_initialized = true;
}

void VulkanRenderer::loadSceneData() {
    try {
        const auto scene = loadGltfScene(std::filesystem::path("assets") / "MetalRoughSpheresNoTextures" / "MetalRoughSpheresNoTextures.glb");
        m_vertices = scene.vertices;
        m_indices = scene.indices;
        m_sceneObjects = scene.objects;
        computeTangents(m_vertices, m_indices);

        if (!scene.materials.empty()) {
            for (size_t index = 0; index < std::min(scene.materials.size(), static_cast<size_t>(kMaxMaterialCount)); ++index) {
                m_materialLibrary[index] = scene.materials[index];
            }
        }
    } catch (...) {
        m_vertices.assign(kVertices.begin(), kVertices.end());
        m_indices.assign(kIndices.begin(), kIndices.end());
        computeTangents(m_vertices, m_indices);
        m_sceneObjects = {
            {glm::translate(glm::mat4(1.0F), glm::vec3(-3.2F, 0.1F, -0.4F)), 0.65F, {0.2F, 1.0F, 0.1F}, 0.15F, 0.0F, 0U, 0U, static_cast<uint32_t>(m_indices.size()), 0, glm::mat4(1.0F)},
            {glm::translate(glm::mat4(1.0F), glm::vec3(-1.4F, -0.3F, 0.8F)), 1.05F, {1.0F, 0.2F, 0.0F}, 0.25F, 0.8F, 1U, 0U, static_cast<uint32_t>(m_indices.size()), 0, glm::mat4(1.0F)},
            {glm::translate(glm::mat4(1.0F), glm::vec3(0.8F, 0.0F, -0.6F)), 0.82F, {0.1F, 1.0F, 0.8F}, 0.20F, 1.6F, 2U, 0U, static_cast<uint32_t>(m_indices.size()), 0, glm::mat4(1.0F)},
        };
    }

    m_indexCount = static_cast<uint32_t>(m_indices.size());
}

VulkanRenderer::~VulkanRenderer() {
    cleanup();
}

void VulkanRenderer::drawFrame() {
    vkWaitForFences(m_device, 1, &m_inFlightFences[m_currentFrame], VK_TRUE, UINT64_MAX);

    uint32_t imageIndex = 0;
    VkResult acquireResult = vkAcquireNextImageKHR(
        m_device,
        m_swapchain,
        UINT64_MAX,
        m_imageAvailableSemaphores[m_currentFrame],
        VK_NULL_HANDLE,
        &imageIndex
    );

    if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchain();
        return;
    }
    if (acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR) {
        throw std::runtime_error("Failed to acquire swapchain image.");
    }

    updateUniformBuffer(imageIndex);
    updateMaterialBuffer(imageIndex);

    vkResetFences(m_device, 1, &m_inFlightFences[m_currentFrame]);
    vkResetCommandBuffer(m_commandBuffers[m_currentFrame], 0);
    recordCommandBuffer(m_commandBuffers[m_currentFrame], imageIndex);

    const VkSemaphore waitSemaphores[] = {m_imageAvailableSemaphores[m_currentFrame]};
    const VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    const VkSemaphore signalSemaphores[] = {m_renderFinishedSemaphores[m_currentFrame]};

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &m_commandBuffers[m_currentFrame];
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    if (vkQueueSubmit(m_graphicsQueue, 1, &submitInfo, m_inFlightFences[m_currentFrame]) != VK_SUCCESS) {
        throw std::runtime_error("Failed to submit draw command buffer.");
    }

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &m_swapchain;
    presentInfo.pImageIndices = &imageIndex;

    const VkResult presentResult = vkQueuePresentKHR(m_presentQueue, &presentInfo);
    if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR || m_framebufferResized) {
        m_framebufferResized = false;
        recreateSwapchain();
    } else if (presentResult != VK_SUCCESS) {
        throw std::runtime_error("Failed to present swapchain image.");
    }

    m_currentFrame = (m_currentFrame + 1) % kMaxFramesInFlight;
}

void VulkanRenderer::waitIdle() const {
    if (m_device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(m_device);
    }
}

void VulkanRenderer::notifyFramebufferResized(int, int) {
    m_framebufferResized = true;
}

void VulkanRenderer::createInstance() {
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "VulkanForge";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.pEngineName = "VulkanForge Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = VK_API_VERSION_1_3;

    uint32_t extensionCount = 0;
    const char** extensions = glfwGetRequiredInstanceExtensions(&extensionCount);

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = extensionCount;
    createInfo.ppEnabledExtensionNames = extensions;

    if (vkCreateInstance(&createInfo, nullptr, &m_instance) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create Vulkan instance.");
    }
}

void VulkanRenderer::createSurface() {
    if (glfwCreateWindowSurface(m_instance, m_window, nullptr, &m_surface) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create window surface.");
    }
}

void VulkanRenderer::pickPhysicalDevice() {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, nullptr);
    if (deviceCount == 0) {
        throw std::runtime_error("No Vulkan-compatible GPU found.");
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, devices.data());
    for (VkPhysicalDevice device : devices) {
        if (isDeviceSuitable(device)) {
            m_physicalDevice = device;
            break;
        }
    }

    if (m_physicalDevice == VK_NULL_HANDLE) {
        throw std::runtime_error("Failed to find a suitable GPU.");
    }
}

void VulkanRenderer::createLogicalDevice() {
    const QueueFamilyIndices indices = findQueueFamilies(m_physicalDevice);
    std::set<uint32_t> uniqueQueueFamilies = {*indices.graphicsFamily, *indices.presentFamily};

    float queuePriority = 1.0F;
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    for (uint32_t queueFamily : uniqueQueueFamilies) {
        VkDeviceQueueCreateInfo queueCreateInfo{};
        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo.queueFamilyIndex = queueFamily;
        queueCreateInfo.queueCount = 1;
        queueCreateInfo.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(queueCreateInfo);
    }

    VkPhysicalDeviceFeatures deviceFeatures{};
    deviceFeatures.samplerAnisotropy = VK_TRUE;

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.pEnabledFeatures = &deviceFeatures;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(m_deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = m_deviceExtensions.data();

    if (vkCreateDevice(m_physicalDevice, &createInfo, nullptr, &m_device) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create logical device.");
    }

    vkGetDeviceQueue(m_device, *indices.graphicsFamily, 0, &m_graphicsQueue);
    vkGetDeviceQueue(m_device, *indices.presentFamily, 0, &m_presentQueue);
}

void VulkanRenderer::createSwapchain() {
    const SwapchainSupportDetails support = querySwapchainSupport(m_physicalDevice);
    const VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(support.formats);
    const VkPresentModeKHR presentMode = choosePresentMode(support.presentModes);
    const VkExtent2D extent = chooseSwapExtent(support.capabilities);

    uint32_t imageCount = support.capabilities.minImageCount + 1;
    if (support.capabilities.maxImageCount > 0 && imageCount > support.capabilities.maxImageCount) {
        imageCount = support.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = m_surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;
    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    const QueueFamilyIndices indices = findQueueFamilies(m_physicalDevice);
    const uint32_t queueFamilyIndices[] = {*indices.graphicsFamily, *indices.presentFamily};
    if (indices.graphicsFamily != indices.presentFamily) {
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    createInfo.preTransform = support.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;

    if (vkCreateSwapchainKHR(m_device, &createInfo, nullptr, &m_swapchain) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create swapchain.");
    }

    vkGetSwapchainImagesKHR(m_device, m_swapchain, &imageCount, nullptr);
    m_swapchainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &imageCount, m_swapchainImages.data());
    m_swapchainImageFormat = surfaceFormat.format;
    m_swapchainExtent = extent;
}

void VulkanRenderer::createImageViews() {
    m_swapchainImageViews.resize(m_swapchainImages.size());
    for (size_t index = 0; index < m_swapchainImages.size(); ++index) {
        m_swapchainImageViews[index] = createImageView(m_swapchainImages[index], m_swapchainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT);
    }
}

void VulkanRenderer::createRenderPass() {
    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = m_swapchainImageFormat;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentDescription depthAttachment{};
    depthAttachment.format = findDepthFormat();
    depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorAttachmentRef{};
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthAttachmentRef{};
    depthAttachmentRef.attachment = 1;
    depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;
    subpass.pDepthStencilAttachment = &depthAttachmentRef;

    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    const std::array<VkAttachmentDescription, 2> attachments = {colorAttachment, depthAttachment};
    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
    renderPassInfo.pAttachments = attachments.data();
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    if (vkCreateRenderPass(m_device, &renderPassInfo, nullptr, &m_renderPass) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create render pass.");
    }
}

void VulkanRenderer::createDescriptorSetLayout() {
    VkDescriptorSetLayoutBinding uboLayoutBinding{};
    uboLayoutBinding.binding = 0;
    uboLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    uboLayoutBinding.descriptorCount = 1;
    uboLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding materialLayoutBinding{};
    materialLayoutBinding.binding = 1;
    materialLayoutBinding.descriptorCount = 1;
    materialLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    materialLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding samplerLayoutBinding{};
    samplerLayoutBinding.binding = 2;
    samplerLayoutBinding.descriptorCount = 1;
    samplerLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    samplerLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding normalSamplerLayoutBinding{};
    normalSamplerLayoutBinding.binding = 3;
    normalSamplerLayoutBinding.descriptorCount = 1;
    normalSamplerLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    normalSamplerLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding environmentLayoutBinding{};
    environmentLayoutBinding.binding = 4;
    environmentLayoutBinding.descriptorCount = 1;
    environmentLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    environmentLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding irradianceLayoutBinding{};
    irradianceLayoutBinding.binding = 5;
    irradianceLayoutBinding.descriptorCount = 1;
    irradianceLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    irradianceLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding prefilteredLayoutBinding{};
    prefilteredLayoutBinding.binding = 6;
    prefilteredLayoutBinding.descriptorCount = 1;
    prefilteredLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    prefilteredLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding brdfLayoutBinding{};
    brdfLayoutBinding.binding = 7;
    brdfLayoutBinding.descriptorCount = 1;
    brdfLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    brdfLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    const std::array<VkDescriptorSetLayoutBinding, 8> bindings = {
        uboLayoutBinding,
        materialLayoutBinding,
        samplerLayoutBinding,
        normalSamplerLayoutBinding,
        environmentLayoutBinding,
        irradianceLayoutBinding,
        prefilteredLayoutBinding,
        brdfLayoutBinding
    };
    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
    layoutInfo.pBindings = bindings.data();

    if (vkCreateDescriptorSetLayout(m_device, &layoutInfo, nullptr, &m_descriptorSetLayout) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create descriptor set layout.");
    }
}

void VulkanRenderer::createGraphicsPipeline() {
    const auto vertShaderCode = readFile("shaders/scene.vert.spv");
    const auto fragShaderCode = readFile("shaders/scene.frag.spv");

    const VkShaderModule vertShaderModule = createShaderModule(vertShaderCode);
    const VkShaderModule fragShaderModule = createShaderModule(fragShaderCode);

    VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
    vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = vertShaderModule;
    vertShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
    fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = fragShaderModule;
    fragShaderStageInfo.pName = "main";

    const VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};
    const auto bindingDescription = Vertex::bindingDescription();
    const auto attributeDescriptions = Vertex::attributeDescriptions();

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size());
    vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport{};
    viewport.width = static_cast<float>(m_swapchainExtent.width);
    viewport.height = static_cast<float>(m_swapchainExtent.height);
    viewport.maxDepth = 1.0F;

    VkRect2D scissor{};
    scissor.extent = m_swapchainExtent;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0F;
    rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &m_descriptorSetLayout;

    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(ObjectPushConstants);
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

    if (vkCreatePipelineLayout(m_device, &pipelineLayoutInfo, nullptr, &m_pipelineLayout) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create pipeline layout.");
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.layout = m_pipelineLayout;
    pipelineInfo.renderPass = m_renderPass;
    pipelineInfo.subpass = 0;

    if (vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_graphicsPipeline) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create graphics pipeline.");
    }

    vkDestroyShaderModule(m_device, fragShaderModule, nullptr);
    vkDestroyShaderModule(m_device, vertShaderModule, nullptr);
}

void VulkanRenderer::createSkyboxPipeline() {
    const auto vertShaderCode = readFile("shaders/skybox.vert.spv");
    const auto fragShaderCode = readFile("shaders/skybox.frag.spv");

    const VkShaderModule vertShaderModule = createShaderModule(vertShaderCode);
    const VkShaderModule fragShaderModule = createShaderModule(fragShaderCode);

    VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
    vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = vertShaderModule;
    vertShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
    fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = fragShaderModule;
    fragShaderStageInfo.pName = "main";

    const VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport{};
    viewport.width = static_cast<float>(m_swapchainExtent.width);
    viewport.height = static_cast<float>(m_swapchainExtent.height);
    viewport.maxDepth = 1.0F;

    VkRect2D scissor{};
    scissor.extent = m_swapchainExtent;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0F;
    rasterizer.cullMode = VK_CULL_MODE_FRONT_BIT;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_FALSE;
    depthStencil.depthWriteEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &m_descriptorSetLayout;

    if (vkCreatePipelineLayout(m_device, &pipelineLayoutInfo, nullptr, &m_skyboxPipelineLayout) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create skybox pipeline layout.");
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.layout = m_skyboxPipelineLayout;
    pipelineInfo.renderPass = m_renderPass;
    pipelineInfo.subpass = 0;

    if (vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_skyboxPipeline) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create skybox pipeline.");
    }

    vkDestroyShaderModule(m_device, fragShaderModule, nullptr);
    vkDestroyShaderModule(m_device, vertShaderModule, nullptr);
}

void VulkanRenderer::createCommandPool() {
    const QueueFamilyIndices queueFamilyIndices = findQueueFamilies(m_physicalDevice);

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = *queueFamilyIndices.graphicsFamily;

    if (vkCreateCommandPool(m_device, &poolInfo, nullptr, &m_commandPool) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create command pool.");
    }
}

void VulkanRenderer::createDepthResources() {
    const VkFormat depthFormat = findDepthFormat();
    createImage(m_swapchainExtent.width, m_swapchainExtent.height, depthFormat, VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                m_depthImage, m_depthImageMemory);
    m_depthImageView = createImageView(m_depthImage, depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);
    transitionImageLayout(m_depthImage, depthFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
}

void VulkanRenderer::createFramebuffers() {
    m_swapchainFramebuffers.resize(m_swapchainImageViews.size());
    for (size_t index = 0; index < m_swapchainImageViews.size(); ++index) {
        const std::array<VkImageView, 2> attachments = {m_swapchainImageViews[index], m_depthImageView};

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = m_renderPass;
        framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        framebufferInfo.pAttachments = attachments.data();
        framebufferInfo.width = m_swapchainExtent.width;
        framebufferInfo.height = m_swapchainExtent.height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(m_device, &framebufferInfo, nullptr, &m_swapchainFramebuffers[index]) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create framebuffer.");
        }
    }
}

void VulkanRenderer::createTextureImage() {
    constexpr uint32_t width = 256;
    constexpr uint32_t height = 256;
    const auto pixels = generateCheckerTexture(width, height);
    const VkDeviceSize imageSize = width * height * 4;

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
    createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 stagingBuffer, stagingBufferMemory);

    void* data = nullptr;
    vkMapMemory(m_device, stagingBufferMemory, 0, imageSize, 0, &data);
    std::memcpy(data, pixels.data(), static_cast<size_t>(imageSize));
    vkUnmapMemory(m_device, stagingBufferMemory);

    createImage(width, height, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_textureImage, m_textureImageMemory);

    transitionImageLayout(m_textureImage, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(stagingBuffer, m_textureImage, width, height);
    transitionImageLayout(m_textureImage, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkDestroyBuffer(m_device, stagingBuffer, nullptr);
    vkFreeMemory(m_device, stagingBufferMemory, nullptr);
}

void VulkanRenderer::createTextureImageView() {
    m_textureImageView = createImageView(m_textureImage, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
}

void VulkanRenderer::createTextureSampler() {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_TRUE;
    samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    if (vkCreateSampler(m_device, &samplerInfo, nullptr, &m_textureSampler) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create texture sampler.");
    }
}

void VulkanRenderer::createNormalTextureImage() {
    constexpr uint32_t width = 256;
    constexpr uint32_t height = 256;
    const auto pixels = generateNormalTexture(width, height);
    const VkDeviceSize imageSize = width * height * 4;

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
    createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 stagingBuffer, stagingBufferMemory);

    void* data = nullptr;
    vkMapMemory(m_device, stagingBufferMemory, 0, imageSize, 0, &data);
    std::memcpy(data, pixels.data(), static_cast<size_t>(imageSize));
    vkUnmapMemory(m_device, stagingBufferMemory);

    createImage(width, height, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_normalTextureImage, m_normalTextureImageMemory);

    transitionImageLayout(m_normalTextureImage, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(stagingBuffer, m_normalTextureImage, width, height);
    transitionImageLayout(m_normalTextureImage, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkDestroyBuffer(m_device, stagingBuffer, nullptr);
    vkFreeMemory(m_device, stagingBufferMemory, nullptr);
}

void VulkanRenderer::createNormalTextureImageView() {
    m_normalTextureImageView = createImageView(m_normalTextureImage, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
}

void VulkanRenderer::createNormalTextureSampler() {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_TRUE;
    samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    if (vkCreateSampler(m_device, &samplerInfo, nullptr, &m_normalTextureSampler) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create normal texture sampler.");
    }
}

void VulkanRenderer::createEnvironmentResources() {
    const auto createSampler = [&](VkSampler& sampler, bool cube, float maxLod) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);

        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = cube ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = cube ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = cube ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.anisotropyEnable = VK_TRUE;
        samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        samplerInfo.maxLod = maxLod;
        if (vkCreateSampler(m_device, &samplerInfo, nullptr, &sampler) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create IBL sampler.");
        }
    };

    const auto upload2D = [&](uint32_t width, uint32_t height, const std::vector<unsigned char>& pixels,
                              VkImage& image, VkDeviceMemory& memory, VkImageView& view, VkSampler& sampler) {
        const VkDeviceSize imageSize = static_cast<VkDeviceSize>(pixels.size());
        VkBuffer stagingBuffer = VK_NULL_HANDLE;
        VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
        createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     stagingBuffer, stagingMemory);
        void* data = nullptr;
        vkMapMemory(m_device, stagingMemory, 0, imageSize, 0, &data);
        std::memcpy(data, pixels.data(), static_cast<size_t>(imageSize));
        vkUnmapMemory(m_device, stagingMemory);

        createImage(width, height, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_TILING_OPTIMAL,
                    VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, image, memory);
        transitionImageLayout(image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        copyBufferToImage(stagingBuffer, image, width, height);
        transitionImageLayout(image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        vkDestroyBuffer(m_device, stagingBuffer, nullptr);
        vkFreeMemory(m_device, stagingMemory, nullptr);

        view = createImageView(image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
        createSampler(sampler, false, 0.0F);
    };

    const auto uploadCubemap = [&](uint32_t baseSize, uint32_t mipLevels,
                                   const std::function<glm::vec3(glm::vec3, float)>& samplerFn,
                                   VkImage& image, VkDeviceMemory& memory, VkImageView& view, VkSampler& sampler) {
        std::vector<unsigned char> pixels;
        std::vector<VkDeviceSize> mipOffsets;
        pixels.reserve(static_cast<size_t>(baseSize * baseSize * 6 * 4 * 2));

        for (uint32_t mip = 0; mip < mipLevels; ++mip) {
            const uint32_t size = std::max(1U, baseSize >> mip);
            mipOffsets.push_back(static_cast<VkDeviceSize>(pixels.size()));
            for (uint32_t face = 0; face < 6; ++face) {
                for (uint32_t y = 0; y < size; ++y) {
                    for (uint32_t x = 0; x < size; ++x) {
                        const glm::vec3 dir = cubemapDirection(face, (x + 0.5F) / static_cast<float>(size), (y + 0.5F) / static_cast<float>(size));
                        const glm::vec3 color = samplerFn(dir, mipLevels > 1 ? static_cast<float>(mip) / static_cast<float>(mipLevels - 1) : 0.0F);
                        const glm::vec3 mapped = glm::clamp(color, glm::vec3(0.0F), glm::vec3(16.0F)) / 16.0F;
                        pixels.push_back(static_cast<unsigned char>(mapped.r * 255.0F));
                        pixels.push_back(static_cast<unsigned char>(mapped.g * 255.0F));
                        pixels.push_back(static_cast<unsigned char>(mapped.b * 255.0F));
                        pixels.push_back(255);
                    }
                }
            }
        }

        const VkDeviceSize imageSize = static_cast<VkDeviceSize>(pixels.size());
        VkBuffer stagingBuffer = VK_NULL_HANDLE;
        VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
        createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     stagingBuffer, stagingMemory);
        void* data = nullptr;
        vkMapMemory(m_device, stagingMemory, 0, imageSize, 0, &data);
        std::memcpy(data, pixels.data(), static_cast<size_t>(imageSize));
        vkUnmapMemory(m_device, stagingMemory);

        createCubemapImage(baseSize, baseSize, mipLevels, VK_FORMAT_R8G8B8A8_UNORM,
                           VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                           image, memory);
        transitionImageLayout(image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, mipLevels, 6);
        copyBufferToCubemap(stagingBuffer, image, baseSize, mipLevels, mipOffsets);
        transitionImageLayout(image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, mipLevels, 6);
        vkDestroyBuffer(m_device, stagingBuffer, nullptr);
        vkFreeMemory(m_device, stagingMemory, nullptr);

        view = createImageView(image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_VIEW_TYPE_CUBE, mipLevels, 6);
        createSampler(sampler, true, static_cast<float>(mipLevels));
    };

    uploadCubemap(128, 1,
        [](glm::vec3 dir, float) { return proceduralSky(dir); },
        m_environmentImage, m_environmentImageMemory, m_environmentImageView, m_environmentSampler);

    uploadCubemap(32, 1,
        [](glm::vec3 dir, float) {
            const glm::vec3 blendA = proceduralSky(glm::normalize(dir + glm::vec3(0.35F, 0.4F, 0.15F)));
            const glm::vec3 blendB = proceduralSky(glm::normalize(dir + glm::vec3(-0.3F, 0.45F, -0.2F)));
            return glm::mix(blendA, blendB, 0.5F) * 0.45F;
        },
        m_irradianceImage, m_irradianceImageMemory, m_irradianceImageView, m_irradianceSampler);

    const glm::vec3 avgSky = (proceduralSky(glm::vec3(0.0F, 1.0F, 0.0F)) + proceduralSky(glm::vec3(0.0F, 0.0F, 1.0F))) * 0.5F;
    uploadCubemap(128, 5,
        [avgSky](glm::vec3 dir, float roughness) {
            return glm::mix(proceduralSky(dir), avgSky, roughness * roughness * 0.85F);
        },
        m_prefilteredImage, m_prefilteredImageMemory, m_prefilteredImageView, m_prefilteredSampler);

    constexpr uint32_t brdfSize = 128;
    std::vector<unsigned char> brdfPixels;
    brdfPixels.reserve(brdfSize * brdfSize * 4);
    for (uint32_t y = 0; y < brdfSize; ++y) {
        for (uint32_t x = 0; x < brdfSize; ++x) {
            const float ndotV = (x + 0.5F) / static_cast<float>(brdfSize);
            const float roughness = (y + 0.5F) / static_cast<float>(brdfSize);
            const glm::vec2 integrated = integrateBrdf(ndotV, roughness);
            brdfPixels.push_back(static_cast<unsigned char>(glm::clamp(integrated.x, 0.0F, 1.0F) * 255.0F));
            brdfPixels.push_back(static_cast<unsigned char>(glm::clamp(integrated.y, 0.0F, 1.0F) * 255.0F));
            brdfPixels.push_back(0);
            brdfPixels.push_back(255);
        }
    }
    upload2D(brdfSize, brdfSize, brdfPixels, m_brdfLutImage, m_brdfLutImageMemory, m_brdfLutImageView, m_brdfLutSampler);
}

void VulkanRenderer::createVertexBuffer() {
    const VkDeviceSize bufferSize = static_cast<VkDeviceSize>(sizeof(Vertex) * m_vertices.size());

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 stagingBuffer, stagingBufferMemory);

    void* data = nullptr;
    vkMapMemory(m_device, stagingBufferMemory, 0, bufferSize, 0, &data);
    std::memcpy(data, m_vertices.data(), static_cast<size_t>(bufferSize));
    vkUnmapMemory(m_device, stagingBufferMemory);

    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_vertexBuffer, m_vertexBufferMemory);
    copyBuffer(stagingBuffer, m_vertexBuffer, bufferSize);

    vkDestroyBuffer(m_device, stagingBuffer, nullptr);
    vkFreeMemory(m_device, stagingBufferMemory, nullptr);
}

void VulkanRenderer::createIndexBuffer() {
    const VkDeviceSize bufferSize = static_cast<VkDeviceSize>(sizeof(uint32_t) * m_indices.size());

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 stagingBuffer, stagingBufferMemory);

    void* data = nullptr;
    vkMapMemory(m_device, stagingBufferMemory, 0, bufferSize, 0, &data);
    std::memcpy(data, m_indices.data(), static_cast<size_t>(bufferSize));
    vkUnmapMemory(m_device, stagingBufferMemory);

    createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_indexBuffer, m_indexBufferMemory);
    copyBuffer(stagingBuffer, m_indexBuffer, bufferSize);

    vkDestroyBuffer(m_device, stagingBuffer, nullptr);
    vkFreeMemory(m_device, stagingBufferMemory, nullptr);
}

void VulkanRenderer::createUniformBuffers() {
    const VkDeviceSize bufferSize = sizeof(UniformBufferObject);
    m_uniformBuffers.resize(m_swapchainImages.size());
    m_uniformBuffersMemory.resize(m_swapchainImages.size());
    m_uniformBuffersMapped.resize(m_swapchainImages.size());

    for (size_t index = 0; index < m_swapchainImages.size(); ++index) {
        createBuffer(bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     m_uniformBuffers[index], m_uniformBuffersMemory[index]);
        vkMapMemory(m_device, m_uniformBuffersMemory[index], 0, bufferSize, 0, &m_uniformBuffersMapped[index]);
    }
}

void VulkanRenderer::createMaterialBuffers() {
    const VkDeviceSize bufferSize = sizeof(MaterialBufferObject);
    m_materialBuffers.resize(m_swapchainImages.size());
    m_materialBuffersMemory.resize(m_swapchainImages.size());
    m_materialBuffersMapped.resize(m_swapchainImages.size());

    for (size_t index = 0; index < m_swapchainImages.size(); ++index) {
        createBuffer(bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     m_materialBuffers[index], m_materialBuffersMemory[index]);
        vkMapMemory(m_device, m_materialBuffersMemory[index], 0, bufferSize, 0, &m_materialBuffersMapped[index]);
    }
}

void VulkanRenderer::createDescriptorPool() {
    const std::array<VkDescriptorPoolSize, 8> poolSizes{{
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, static_cast<uint32_t>(m_swapchainImages.size())},
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, static_cast<uint32_t>(m_swapchainImages.size())},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, static_cast<uint32_t>(m_swapchainImages.size())},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, static_cast<uint32_t>(m_swapchainImages.size())},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, static_cast<uint32_t>(m_swapchainImages.size())},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, static_cast<uint32_t>(m_swapchainImages.size())},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, static_cast<uint32_t>(m_swapchainImages.size())},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, static_cast<uint32_t>(m_swapchainImages.size())},
    }};

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
    poolInfo.pPoolSizes = poolSizes.data();
    poolInfo.maxSets = static_cast<uint32_t>(m_swapchainImages.size());

    if (vkCreateDescriptorPool(m_device, &poolInfo, nullptr, &m_descriptorPool) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create descriptor pool.");
    }
}

void VulkanRenderer::createDescriptorSets() {
    std::vector<VkDescriptorSetLayout> layouts(m_swapchainImages.size(), m_descriptorSetLayout);
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = m_descriptorPool;
    allocInfo.descriptorSetCount = static_cast<uint32_t>(m_swapchainImages.size());
    allocInfo.pSetLayouts = layouts.data();

    m_descriptorSets.resize(m_swapchainImages.size());
    if (vkAllocateDescriptorSets(m_device, &allocInfo, m_descriptorSets.data()) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate descriptor sets.");
    }

    for (size_t index = 0; index < m_swapchainImages.size(); ++index) {
        VkDescriptorBufferInfo bufferInfo{};
        bufferInfo.buffer = m_uniformBuffers[index];
        bufferInfo.range = sizeof(UniformBufferObject);

        VkDescriptorBufferInfo materialBufferInfo{};
        materialBufferInfo.buffer = m_materialBuffers[index];
        materialBufferInfo.range = sizeof(MaterialBufferObject);

        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView = m_textureImageView;
        imageInfo.sampler = m_textureSampler;

        VkDescriptorImageInfo normalImageInfo{};
        normalImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        normalImageInfo.imageView = m_normalTextureImageView;
        normalImageInfo.sampler = m_normalTextureSampler;

        VkDescriptorImageInfo environmentImageInfo{};
        environmentImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        environmentImageInfo.imageView = m_environmentImageView;
        environmentImageInfo.sampler = m_environmentSampler;

        VkDescriptorImageInfo irradianceImageInfo{};
        irradianceImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        irradianceImageInfo.imageView = m_irradianceImageView;
        irradianceImageInfo.sampler = m_irradianceSampler;

        VkDescriptorImageInfo prefilteredImageInfo{};
        prefilteredImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        prefilteredImageInfo.imageView = m_prefilteredImageView;
        prefilteredImageInfo.sampler = m_prefilteredSampler;

        VkDescriptorImageInfo brdfImageInfo{};
        brdfImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        brdfImageInfo.imageView = m_brdfLutImageView;
        brdfImageInfo.sampler = m_brdfLutSampler;

        std::array<VkWriteDescriptorSet, 8> descriptorWrites{};
        descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[0].dstSet = m_descriptorSets[index];
        descriptorWrites[0].dstBinding = 0;
        descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrites[0].descriptorCount = 1;
        descriptorWrites[0].pBufferInfo = &bufferInfo;

        descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[1].dstSet = m_descriptorSets[index];
        descriptorWrites[1].dstBinding = 1;
        descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrites[1].descriptorCount = 1;
        descriptorWrites[1].pBufferInfo = &materialBufferInfo;

        descriptorWrites[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[2].dstSet = m_descriptorSets[index];
        descriptorWrites[2].dstBinding = 2;
        descriptorWrites[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrites[2].descriptorCount = 1;
        descriptorWrites[2].pImageInfo = &imageInfo;

        descriptorWrites[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[3].dstSet = m_descriptorSets[index];
        descriptorWrites[3].dstBinding = 3;
        descriptorWrites[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrites[3].descriptorCount = 1;
        descriptorWrites[3].pImageInfo = &normalImageInfo;

        descriptorWrites[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[4].dstSet = m_descriptorSets[index];
        descriptorWrites[4].dstBinding = 4;
        descriptorWrites[4].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrites[4].descriptorCount = 1;
        descriptorWrites[4].pImageInfo = &environmentImageInfo;

        descriptorWrites[5].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[5].dstSet = m_descriptorSets[index];
        descriptorWrites[5].dstBinding = 5;
        descriptorWrites[5].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrites[5].descriptorCount = 1;
        descriptorWrites[5].pImageInfo = &irradianceImageInfo;

        descriptorWrites[6].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[6].dstSet = m_descriptorSets[index];
        descriptorWrites[6].dstBinding = 6;
        descriptorWrites[6].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrites[6].descriptorCount = 1;
        descriptorWrites[6].pImageInfo = &prefilteredImageInfo;

        descriptorWrites[7].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[7].dstSet = m_descriptorSets[index];
        descriptorWrites[7].dstBinding = 7;
        descriptorWrites[7].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrites[7].descriptorCount = 1;
        descriptorWrites[7].pImageInfo = &brdfImageInfo;

        vkUpdateDescriptorSets(m_device, static_cast<uint32_t>(descriptorWrites.size()), descriptorWrites.data(), 0, nullptr);
    }
}

void VulkanRenderer::createCommandBuffers() {
    m_commandBuffers.resize(kMaxFramesInFlight);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = m_commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = static_cast<uint32_t>(m_commandBuffers.size());

    if (vkAllocateCommandBuffers(m_device, &allocInfo, m_commandBuffers.data()) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate command buffers.");
    }
}

void VulkanRenderer::createSyncObjects() {
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (int index = 0; index < kMaxFramesInFlight; ++index) {
        if (vkCreateSemaphore(m_device, &semaphoreInfo, nullptr, &m_imageAvailableSemaphores[index]) != VK_SUCCESS ||
            vkCreateSemaphore(m_device, &semaphoreInfo, nullptr, &m_renderFinishedSemaphores[index]) != VK_SUCCESS ||
            vkCreateFence(m_device, &fenceInfo, nullptr, &m_inFlightFences[index]) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create synchronization objects.");
        }
    }
}

void VulkanRenderer::recreateSwapchain() {
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(m_window, &width, &height);
    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(m_window, &width, &height);
        glfwWaitEvents();
    }

    vkDeviceWaitIdle(m_device);

    cleanupSwapchain();
    createSwapchain();
    createImageViews();
    createRenderPass();
    createGraphicsPipeline();
    createSkyboxPipeline();
    createDepthResources();
    createFramebuffers();
    cleanupPerFrameResources();
    createUniformBuffers();
    createMaterialBuffers();
    createDescriptorPool();
    createDescriptorSets();
}

void VulkanRenderer::cleanupSwapchain() {
    for (VkFramebuffer framebuffer : m_swapchainFramebuffers) {
        vkDestroyFramebuffer(m_device, framebuffer, nullptr);
    }
    m_swapchainFramebuffers.clear();

    if (m_depthImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_device, m_depthImageView, nullptr);
        m_depthImageView = VK_NULL_HANDLE;
    }
    if (m_depthImage != VK_NULL_HANDLE) {
        vkDestroyImage(m_device, m_depthImage, nullptr);
        m_depthImage = VK_NULL_HANDLE;
    }
    if (m_depthImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_device, m_depthImageMemory, nullptr);
        m_depthImageMemory = VK_NULL_HANDLE;
    }

    if (m_graphicsPipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(m_device, m_graphicsPipeline, nullptr);
        m_graphicsPipeline = VK_NULL_HANDLE;
    }
    if (m_skyboxPipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(m_device, m_skyboxPipeline, nullptr);
        m_skyboxPipeline = VK_NULL_HANDLE;
    }
    if (m_pipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(m_device, m_pipelineLayout, nullptr);
        m_pipelineLayout = VK_NULL_HANDLE;
    }
    if (m_skyboxPipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(m_device, m_skyboxPipelineLayout, nullptr);
        m_skyboxPipelineLayout = VK_NULL_HANDLE;
    }
    if (m_renderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(m_device, m_renderPass, nullptr);
        m_renderPass = VK_NULL_HANDLE;
    }

    for (VkImageView imageView : m_swapchainImageViews) {
        vkDestroyImageView(m_device, imageView, nullptr);
    }
    m_swapchainImageViews.clear();

    if (m_swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
        m_swapchain = VK_NULL_HANDLE;
    }
}

void VulkanRenderer::cleanup() {
    if (!m_initialized) {
        return;
    }

    vkDeviceWaitIdle(m_device);
    cleanupSwapchain();

    if (m_textureSampler != VK_NULL_HANDLE) {
        vkDestroySampler(m_device, m_textureSampler, nullptr);
    }
    if (m_textureImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_device, m_textureImageView, nullptr);
    }
    if (m_textureImage != VK_NULL_HANDLE) {
        vkDestroyImage(m_device, m_textureImage, nullptr);
    }
    if (m_textureImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_device, m_textureImageMemory, nullptr);
    }
    if (m_normalTextureSampler != VK_NULL_HANDLE) {
        vkDestroySampler(m_device, m_normalTextureSampler, nullptr);
    }
    if (m_normalTextureImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_device, m_normalTextureImageView, nullptr);
    }
    if (m_normalTextureImage != VK_NULL_HANDLE) {
        vkDestroyImage(m_device, m_normalTextureImage, nullptr);
    }
    if (m_normalTextureImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_device, m_normalTextureImageMemory, nullptr);
    }
    if (m_environmentSampler != VK_NULL_HANDLE) {
        vkDestroySampler(m_device, m_environmentSampler, nullptr);
    }
    if (m_environmentImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_device, m_environmentImageView, nullptr);
    }
    if (m_environmentImage != VK_NULL_HANDLE) {
        vkDestroyImage(m_device, m_environmentImage, nullptr);
    }
    if (m_environmentImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_device, m_environmentImageMemory, nullptr);
    }
    if (m_irradianceSampler != VK_NULL_HANDLE) {
        vkDestroySampler(m_device, m_irradianceSampler, nullptr);
    }
    if (m_irradianceImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_device, m_irradianceImageView, nullptr);
    }
    if (m_irradianceImage != VK_NULL_HANDLE) {
        vkDestroyImage(m_device, m_irradianceImage, nullptr);
    }
    if (m_irradianceImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_device, m_irradianceImageMemory, nullptr);
    }
    if (m_prefilteredSampler != VK_NULL_HANDLE) {
        vkDestroySampler(m_device, m_prefilteredSampler, nullptr);
    }
    if (m_prefilteredImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_device, m_prefilteredImageView, nullptr);
    }
    if (m_prefilteredImage != VK_NULL_HANDLE) {
        vkDestroyImage(m_device, m_prefilteredImage, nullptr);
    }
    if (m_prefilteredImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_device, m_prefilteredImageMemory, nullptr);
    }
    if (m_brdfLutSampler != VK_NULL_HANDLE) {
        vkDestroySampler(m_device, m_brdfLutSampler, nullptr);
    }
    if (m_brdfLutImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_device, m_brdfLutImageView, nullptr);
    }
    if (m_brdfLutImage != VK_NULL_HANDLE) {
        vkDestroyImage(m_device, m_brdfLutImage, nullptr);
    }
    if (m_brdfLutImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(m_device, m_brdfLutImageMemory, nullptr);
    }

    cleanupPerFrameResources();
    if (m_descriptorSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(m_device, m_descriptorSetLayout, nullptr);
    }

    if (m_indexBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(m_device, m_indexBuffer, nullptr);
        vkFreeMemory(m_device, m_indexBufferMemory, nullptr);
    }
    if (m_vertexBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(m_device, m_vertexBuffer, nullptr);
        vkFreeMemory(m_device, m_vertexBufferMemory, nullptr);
    }

    for (int index = 0; index < kMaxFramesInFlight; ++index) {
        vkDestroySemaphore(m_device, m_renderFinishedSemaphores[index], nullptr);
        vkDestroySemaphore(m_device, m_imageAvailableSemaphores[index], nullptr);
        vkDestroyFence(m_device, m_inFlightFences[index], nullptr);
    }

    if (m_commandPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(m_device, m_commandPool, nullptr);
    }
    if (m_device != VK_NULL_HANDLE) {
        vkDestroyDevice(m_device, nullptr);
    }
    if (m_surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    }
    if (m_instance != VK_NULL_HANDLE) {
        vkDestroyInstance(m_instance, nullptr);
    }
}

void VulkanRenderer::cleanupPerFrameResources() {
    for (size_t index = 0; index < m_uniformBuffers.size(); ++index) {
        if (m_uniformBuffersMapped[index] != nullptr) {
            vkUnmapMemory(m_device, m_uniformBuffersMemory[index]);
        }
        if (m_uniformBuffers[index] != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_device, m_uniformBuffers[index], nullptr);
        }
        if (m_uniformBuffersMemory[index] != VK_NULL_HANDLE) {
            vkFreeMemory(m_device, m_uniformBuffersMemory[index], nullptr);
        }
    }
    m_uniformBuffers.clear();
    m_uniformBuffersMemory.clear();
    m_uniformBuffersMapped.clear();

    for (size_t index = 0; index < m_materialBuffers.size(); ++index) {
        if (m_materialBuffersMapped[index] != nullptr) {
            vkUnmapMemory(m_device, m_materialBuffersMemory[index]);
        }
        if (m_materialBuffers[index] != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_device, m_materialBuffers[index], nullptr);
        }
        if (m_materialBuffersMemory[index] != VK_NULL_HANDLE) {
            vkFreeMemory(m_device, m_materialBuffersMemory[index], nullptr);
        }
    }
    m_materialBuffers.clear();
    m_materialBuffersMemory.clear();
    m_materialBuffersMapped.clear();

    if (m_descriptorPool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(m_device, m_descriptorPool, nullptr);
        m_descriptorPool = VK_NULL_HANDLE;
    }
    m_descriptorSets.clear();
}

void VulkanRenderer::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        throw std::runtime_error("Failed to begin recording command buffer.");
    }

    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color.float32[0] = 0.05F;
    clearValues[0].color.float32[1] = 0.07F;
    clearValues[0].color.float32[2] = 0.12F;
    clearValues[0].color.float32[3] = 1.0F;
    clearValues[1].depthStencil = {1.0F, 0};

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = m_renderPass;
    renderPassInfo.framebuffer = m_swapchainFramebuffers[imageIndex];
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = m_swapchainExtent;
    renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_skyboxPipeline);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_skyboxPipelineLayout, 0, 1, &m_descriptorSets[imageIndex], 0, nullptr);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_graphicsPipeline);

    const VkBuffer vertexBuffers[] = {m_vertexBuffer};
    const VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
    vkCmdBindIndexBuffer(commandBuffer, m_indexBuffer, 0, VK_INDEX_TYPE_UINT32);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout, 0, 1, &m_descriptorSets[imageIndex], 0, nullptr);
    for (const auto& object : m_sceneObjects) {
        ObjectPushConstants pushConstants{};
        pushConstants.model = object.modelMatrix;
        pushConstants.materialIndex = object.materialIndex;
        vkCmdPushConstants(commandBuffer, m_pipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0, sizeof(ObjectPushConstants), &pushConstants);
        vkCmdDrawIndexed(commandBuffer, object.indexCount, 1, object.firstIndex, object.vertexOffset, 0);
    }
    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to record command buffer.");
    }
}

void VulkanRenderer::updateUniformBuffer(uint32_t currentImage) {
    const float time = std::chrono::duration<float>(std::chrono::steady_clock::now() - m_startTime).count();
    updateScene(time);

    UniformBufferObject ubo{};
    const glm::vec3 cameraPosition = glm::vec3(0.0F, 2.6F, 9.5F);
    ubo.view = glm::lookAt(cameraPosition, glm::vec3(0.0F, -0.2F, 0.0F), glm::vec3(0.0F, 1.0F, 0.0F));
    ubo.projection = glm::perspective(glm::radians(50.0F),
        static_cast<float>(m_swapchainExtent.width) / static_cast<float>(m_swapchainExtent.height), 0.1F, 100.0F);
    ubo.projection[1][1] *= -1.0F;
    ubo.cameraPosition = glm::vec4(cameraPosition, 1.0F);

    std::memcpy(m_uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}

void VulkanRenderer::updateMaterialBuffer(uint32_t currentImage) {
    const float time = std::chrono::duration<float>(std::chrono::steady_clock::now() - m_startTime).count();

    MaterialBufferObject materialBuffer{};
    const Material animatedMaterial = mixMaterial(m_materialPresets[0], m_materialPresets[2], (std::sin(time * 1.2F) * 0.5F) + 0.5F);
    m_materialLibrary[std::min<uint32_t>(2, kMaxMaterialCount - 1)] = animatedMaterial;

    for (uint32_t index = 0; index < kMaxMaterialCount; ++index) {
        const Material& material = m_materialLibrary[index];
        materialBuffer.materials[index] = {
            material.albedoFactor,
            material.emissiveFactor,
            glm::vec4(material.metallic, material.roughness, material.textureWeight, 0.0F),
        };
    }
    materialBuffer.lightDirection = glm::vec4(glm::normalize(glm::vec3(-0.45F, 1.15F, 0.35F)), 0.0F);
    materialBuffer.lightRadiance = glm::vec4(1.0F, 0.96F, 0.92F, 5.5F);
    materialBuffer.environment = glm::vec4(0.028F, 0.034F, 0.042F, 0.22F);

    std::memcpy(m_materialBuffersMapped[currentImage], &materialBuffer, sizeof(materialBuffer));
}

void VulkanRenderer::updateScene(float time) {
    for (auto& object : m_sceneObjects) {
        const float bob = std::sin(time * object.rotationSpeed + object.bobOffset) * object.bobAmplitude;
        glm::mat4 model = glm::translate(glm::mat4(1.0F), glm::vec3(0.0F, bob, 0.0F)) * object.baseTransform;
        model = glm::rotate(model, time * object.rotationSpeed, glm::normalize(object.rotationAxis));
        object.modelMatrix = model;
    }
}

VulkanRenderer::QueueFamilyIndices VulkanRenderer::findQueueFamilies(VkPhysicalDevice device) const {
    QueueFamilyIndices indices;

    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    int familyIndex = 0;
    for (const auto& queueFamily : queueFamilies) {
        if ((queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0) {
            indices.graphicsFamily = static_cast<uint32_t>(familyIndex);
        }

        VkBool32 presentSupport = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, static_cast<uint32_t>(familyIndex), m_surface, &presentSupport);
        if (presentSupport == VK_TRUE) {
            indices.presentFamily = static_cast<uint32_t>(familyIndex);
        }

        if (indices.isComplete()) {
            break;
        }

        ++familyIndex;
    }

    return indices;
}

VulkanRenderer::SwapchainSupportDetails VulkanRenderer::querySwapchainSupport(VkPhysicalDevice device) const {
    SwapchainSupportDetails details;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, m_surface, &details.capabilities);

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_surface, &formatCount, nullptr);
    if (formatCount != 0) {
        details.formats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_surface, &formatCount, details.formats.data());
    }

    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_surface, &presentModeCount, nullptr);
    if (presentModeCount != 0) {
        details.presentModes.resize(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_surface, &presentModeCount, details.presentModes.data());
    }

    return details;
}

bool VulkanRenderer::isDeviceSuitable(VkPhysicalDevice device) const {
    const QueueFamilyIndices indices = findQueueFamilies(device);
    const bool extensionsSupported = checkDeviceExtensionSupport(device);

    bool swapchainAdequate = false;
    if (extensionsSupported) {
        const auto swapchainSupport = querySwapchainSupport(device);
        swapchainAdequate = !swapchainSupport.formats.empty() && !swapchainSupport.presentModes.empty();
    }

    VkPhysicalDeviceFeatures supportedFeatures{};
    vkGetPhysicalDeviceFeatures(device, &supportedFeatures);

    return indices.isComplete() && extensionsSupported && swapchainAdequate && supportedFeatures.samplerAnisotropy;
}

bool VulkanRenderer::checkDeviceExtensionSupport(VkPhysicalDevice device) const {
    uint32_t extensionCount = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

    std::unordered_set<std::string> requiredExtensions(m_deviceExtensions.begin(), m_deviceExtensions.end());
    for (const auto& extension : availableExtensions) {
        requiredExtensions.erase(extension.extensionName);
    }

    return requiredExtensions.empty();
}

VkSurfaceFormatKHR VulkanRenderer::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) const {
    for (const auto& availableFormat : availableFormats) {
        if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
            availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return availableFormat;
        }
    }

    return availableFormats.front();
}

VkPresentModeKHR VulkanRenderer::choosePresentMode(const std::vector<VkPresentModeKHR>& availableModes) const {
    for (const auto& availableMode : availableModes) {
        if (availableMode == VK_PRESENT_MODE_MAILBOX_KHR) {
            return availableMode;
        }
    }

    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VulkanRenderer::chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities) const {
    if (capabilities.currentExtent.width != UINT32_MAX) {
        return capabilities.currentExtent;
    }

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(m_window, &width, &height);

    VkExtent2D actualExtent = {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
    actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    return actualExtent;
}

VkFormat VulkanRenderer::findDepthFormat() const {
    return findSupportedFormat({VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT},
                               VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}

VkFormat VulkanRenderer::findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const {
    for (VkFormat format : candidates) {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(m_physicalDevice, format, &properties);

        if (tiling == VK_IMAGE_TILING_LINEAR && (properties.linearTilingFeatures & features) == features) {
            return format;
        }
        if (tiling == VK_IMAGE_TILING_OPTIMAL && (properties.optimalTilingFeatures & features) == features) {
            return format;
        }
    }

    throw std::runtime_error("Failed to find supported format.");
}

uint32_t VulkanRenderer::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const {
    VkPhysicalDeviceMemoryProperties memoryProperties{};
    vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &memoryProperties);

    for (uint32_t index = 0; index < memoryProperties.memoryTypeCount; ++index) {
        if ((typeFilter & (1U << index)) != 0 && (memoryProperties.memoryTypes[index].propertyFlags & properties) == properties) {
            return index;
        }
    }

    throw std::runtime_error("Failed to find suitable memory type.");
}

void VulkanRenderer::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
                                  VkBuffer& buffer, VkDeviceMemory& bufferMemory) const {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(m_device, &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create buffer.");
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetBufferMemoryRequirements(m_device, buffer, &memoryRequirements);

    VkMemoryAllocateInfo allocateInfo{};
    allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocateInfo.allocationSize = memoryRequirements.size;
    allocateInfo.memoryTypeIndex = findMemoryType(memoryRequirements.memoryTypeBits, properties);

    if (vkAllocateMemory(m_device, &allocateInfo, nullptr, &bufferMemory) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate buffer memory.");
    }

    vkBindBufferMemory(m_device, buffer, bufferMemory, 0);
}

void VulkanRenderer::copyBuffer(VkBuffer source, VkBuffer destination, VkDeviceSize size) const {
    const VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkBufferCopy copyRegion{};
    copyRegion.size = size;
    vkCmdCopyBuffer(commandBuffer, source, destination, 1, &copyRegion);

    endSingleTimeCommands(commandBuffer);
}

void VulkanRenderer::createImage(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage,
                                 VkMemoryPropertyFlags properties, VkImage& image, VkDeviceMemory& imageMemory) const {
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = format;
    imageInfo.tiling = tiling;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = usage;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(m_device, &imageInfo, nullptr, &image) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create image.");
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetImageMemoryRequirements(m_device, image, &memoryRequirements);

    VkMemoryAllocateInfo allocateInfo{};
    allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocateInfo.allocationSize = memoryRequirements.size;
    allocateInfo.memoryTypeIndex = findMemoryType(memoryRequirements.memoryTypeBits, properties);

    if (vkAllocateMemory(m_device, &allocateInfo, nullptr, &imageMemory) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate image memory.");
    }

    vkBindImageMemory(m_device, image, imageMemory, 0);
}

void VulkanRenderer::createCubemapImage(uint32_t width, uint32_t height, uint32_t mipLevels, VkFormat format, VkImageUsageFlags usage,
                                        VkImage& image, VkDeviceMemory& imageMemory) const {
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent = {width, height, 1};
    imageInfo.mipLevels = mipLevels;
    imageInfo.arrayLayers = 6;
    imageInfo.format = format;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = usage;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;

    if (vkCreateImage(m_device, &imageInfo, nullptr, &image) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create cubemap image.");
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetImageMemoryRequirements(m_device, image, &memoryRequirements);

    VkMemoryAllocateInfo allocateInfo{};
    allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocateInfo.allocationSize = memoryRequirements.size;
    allocateInfo.memoryTypeIndex = findMemoryType(memoryRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    if (vkAllocateMemory(m_device, &allocateInfo, nullptr, &imageMemory) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate cubemap memory.");
    }

    vkBindImageMemory(m_device, image, imageMemory, 0);
}

VkImageView VulkanRenderer::createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags,
                                            VkImageViewType viewType, uint32_t mipLevels, uint32_t layerCount) const {
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = image;
    viewInfo.viewType = viewType;
    viewInfo.format = format;
    viewInfo.subresourceRange.aspectMask = aspectFlags;
    viewInfo.subresourceRange.levelCount = mipLevels;
    viewInfo.subresourceRange.layerCount = layerCount;

    VkImageView imageView = VK_NULL_HANDLE;
    if (vkCreateImageView(m_device, &viewInfo, nullptr, &imageView) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create image view.");
    }

    return imageView;
}

void VulkanRenderer::transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout,
                                           uint32_t mipLevels, uint32_t layerCount) const {
    const VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = mipLevels;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = layerCount;

    VkPipelineStageFlags sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    VkPipelineStageFlags destinationStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;

    if (newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) {
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        if (format == VK_FORMAT_D32_SFLOAT_S8_UINT || format == VK_FORMAT_D24_UNORM_S8_UINT) {
            barrier.subresourceRange.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
        }
    } else {
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    }

    if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    } else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    } else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) {
        barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        destinationStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    } else {
        throw std::runtime_error("Unsupported image layout transition.");
    }

    vkCmdPipelineBarrier(commandBuffer, sourceStage, destinationStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    endSingleTimeCommands(commandBuffer);
}

void VulkanRenderer::copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) const {
    const VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent = {width, height, 1};

    vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    endSingleTimeCommands(commandBuffer);
}

void VulkanRenderer::copyBufferToCubemap(VkBuffer buffer, VkImage image, uint32_t baseSize, uint32_t mipLevels,
                                         const std::vector<VkDeviceSize>& mipOffsets) const {
    const VkCommandBuffer commandBuffer = beginSingleTimeCommands();
    std::vector<VkBufferImageCopy> regions;
    regions.reserve(mipLevels * 6);

    for (uint32_t mip = 0; mip < mipLevels; ++mip) {
        const uint32_t size = std::max(1U, baseSize >> mip);
        VkDeviceSize offset = mipOffsets[mip];
        const VkDeviceSize faceSize = static_cast<VkDeviceSize>(size) * static_cast<VkDeviceSize>(size) * 4;
        for (uint32_t face = 0; face < 6; ++face) {
            VkBufferImageCopy region{};
            region.bufferOffset = offset + faceSize * face;
            region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            region.imageSubresource.mipLevel = mip;
            region.imageSubresource.baseArrayLayer = face;
            region.imageSubresource.layerCount = 1;
            region.imageExtent = {size, size, 1};
            regions.push_back(region);
        }
    }

    vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           static_cast<uint32_t>(regions.size()), regions.data());
    endSingleTimeCommands(commandBuffer);
}

VkCommandBuffer VulkanRenderer::beginSingleTimeCommands() const {
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = m_commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(m_device, &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    return commandBuffer;
}

void VulkanRenderer::endSingleTimeCommands(VkCommandBuffer commandBuffer) const {
    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(m_graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_graphicsQueue);
    vkFreeCommandBuffers(m_device, m_commandPool, 1, &commandBuffer);
}

std::vector<char> VulkanRenderer::readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + filename);
    }

    const size_t fileSize = static_cast<size_t>(file.tellg());
    std::vector<char> buffer(fileSize);
    file.seekg(0);
    file.read(buffer.data(), static_cast<std::streamsize>(fileSize));
    return buffer;
}

VkShaderModule VulkanRenderer::createShaderModule(const std::vector<char>& code) const {
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule = VK_NULL_HANDLE;
    if (vkCreateShaderModule(m_device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create shader module.");
    }

    return shaderModule;
}

}  // namespace forge
