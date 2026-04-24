#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>

struct GLFWwindow;

namespace forge {

class VulkanRenderer {
public:
    void initialize(GLFWwindow* window);
    void drawFrame();
    void waitIdle() const;
    void notifyFramebufferResized(int width, int height);
    ~VulkanRenderer();

    static constexpr int kMaxFramesInFlight = 2;
    static constexpr uint32_t kMaxMaterialCount = 32;

    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec4 tangent;
        glm::vec3 color;
        glm::vec2 uv;

        static VkVertexInputBindingDescription bindingDescription();
        static std::array<VkVertexInputAttributeDescription, 5> attributeDescriptions();
    };

    struct UniformBufferObject {
        glm::mat4 view;
        glm::mat4 projection;
        glm::vec4 cameraPosition;
    };

    struct Material {
        glm::vec4 albedoFactor;
        glm::vec4 emissiveFactor;
        float metallic = 0.0F;
        float roughness = 1.0F;
        float textureWeight = 1.0F;
        float padding = 0.0F;
    };

    struct MaterialGpu {
        glm::vec4 albedoFactor;
        glm::vec4 emissiveFactor;
        glm::vec4 shading;
    };

    struct MaterialBufferObject {
        std::array<MaterialGpu, kMaxMaterialCount> materials;
        glm::vec4 lightDirection;
        glm::vec4 lightRadiance;
        glm::vec4 environment;
    };

    struct SceneObject {
        glm::mat4 baseTransform;
        float rotationSpeed;
        glm::vec3 rotationAxis;
        float bobAmplitude;
        float bobOffset;
        uint32_t materialIndex;
        uint32_t firstIndex;
        uint32_t indexCount;
        int32_t vertexOffset;
        glm::mat4 modelMatrix;
    };

    struct ObjectPushConstants {
        glm::mat4 model;
        uint32_t materialIndex;
    };

    struct QueueFamilyIndices {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;

        bool isComplete() const;
    };

    struct SwapchainSupportDetails {
        VkSurfaceCapabilitiesKHR capabilities{};
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

private:

    void createInstance();
    void createSurface();
    void pickPhysicalDevice();
    void createLogicalDevice();
    void createSwapchain();
    void createImageViews();
    void createRenderPass();
    void createDescriptorSetLayout();
    void createGraphicsPipeline();
    void createSkyboxPipeline();
    void createCommandPool();
    void createDepthResources();
    void createFramebuffers();
    void createTextureImage();
    void createTextureImageView();
    void createTextureSampler();
    void createNormalTextureImage();
    void createNormalTextureImageView();
    void createNormalTextureSampler();
    void createEnvironmentResources();
    void loadSceneData();
    void createVertexBuffer();
    void createIndexBuffer();
    void createUniformBuffers();
    void createMaterialBuffers();
    void createDescriptorPool();
    void createDescriptorSets();
    void createCommandBuffers();
    void createSyncObjects();

    void recreateSwapchain();
    void cleanupSwapchain();
    void cleanup();
    void cleanupPerFrameResources();

    void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    void updateUniformBuffer(uint32_t currentImage);
    void updateMaterialBuffer(uint32_t currentImage);
    void updateScene(float time);

    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device) const;
    SwapchainSupportDetails querySwapchainSupport(VkPhysicalDevice device) const;
    bool isDeviceSuitable(VkPhysicalDevice device) const;
    bool checkDeviceExtensionSupport(VkPhysicalDevice device) const;

    VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) const;
    VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& availableModes) const;
    VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities) const;
    VkFormat findDepthFormat() const;
    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const;

    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;
    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory) const;
    void copyBuffer(VkBuffer source, VkBuffer destination, VkDeviceSize size) const;
    void createImage(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage,
                     VkMemoryPropertyFlags properties, VkImage& image, VkDeviceMemory& imageMemory) const;
    void createCubemapImage(uint32_t width, uint32_t height, uint32_t mipLevels, VkFormat format, VkImageUsageFlags usage,
                            VkImage& image, VkDeviceMemory& imageMemory) const;
    VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags,
                                VkImageViewType viewType = VK_IMAGE_VIEW_TYPE_2D,
                                uint32_t mipLevels = 1, uint32_t layerCount = 1) const;
    void transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout,
                               uint32_t mipLevels = 1, uint32_t layerCount = 1) const;
    void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) const;
    void copyBufferToCubemap(VkBuffer buffer, VkImage image, uint32_t baseSize, uint32_t mipLevels,
                             const std::vector<VkDeviceSize>& mipOffsets) const;

    VkCommandBuffer beginSingleTimeCommands() const;
    void endSingleTimeCommands(VkCommandBuffer commandBuffer) const;

    static std::vector<char> readFile(const std::string& filename);
    VkShaderModule createShaderModule(const std::vector<char>& code) const;

    GLFWwindow* m_window = nullptr;

    VkInstance m_instance = VK_NULL_HANDLE;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    VkQueue m_graphicsQueue = VK_NULL_HANDLE;
    VkQueue m_presentQueue = VK_NULL_HANDLE;

    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
    std::vector<VkImage> m_swapchainImages;
    VkFormat m_swapchainImageFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D m_swapchainExtent{};
    std::vector<VkImageView> m_swapchainImageViews;
    std::vector<VkFramebuffer> m_swapchainFramebuffers;

    VkRenderPass m_renderPass = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_descriptorSetLayout = VK_NULL_HANDLE;
    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_graphicsPipeline = VK_NULL_HANDLE;
    VkPipelineLayout m_skyboxPipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_skyboxPipeline = VK_NULL_HANDLE;

    VkCommandPool m_commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> m_commandBuffers;

    VkImage m_depthImage = VK_NULL_HANDLE;
    VkDeviceMemory m_depthImageMemory = VK_NULL_HANDLE;
    VkImageView m_depthImageView = VK_NULL_HANDLE;

    VkImage m_textureImage = VK_NULL_HANDLE;
    VkDeviceMemory m_textureImageMemory = VK_NULL_HANDLE;
    VkImageView m_textureImageView = VK_NULL_HANDLE;
    VkSampler m_textureSampler = VK_NULL_HANDLE;
    VkImage m_normalTextureImage = VK_NULL_HANDLE;
    VkDeviceMemory m_normalTextureImageMemory = VK_NULL_HANDLE;
    VkImageView m_normalTextureImageView = VK_NULL_HANDLE;
    VkSampler m_normalTextureSampler = VK_NULL_HANDLE;
    VkImage m_environmentImage = VK_NULL_HANDLE;
    VkDeviceMemory m_environmentImageMemory = VK_NULL_HANDLE;
    VkImageView m_environmentImageView = VK_NULL_HANDLE;
    VkSampler m_environmentSampler = VK_NULL_HANDLE;
    VkImage m_irradianceImage = VK_NULL_HANDLE;
    VkDeviceMemory m_irradianceImageMemory = VK_NULL_HANDLE;
    VkImageView m_irradianceImageView = VK_NULL_HANDLE;
    VkSampler m_irradianceSampler = VK_NULL_HANDLE;
    VkImage m_prefilteredImage = VK_NULL_HANDLE;
    VkDeviceMemory m_prefilteredImageMemory = VK_NULL_HANDLE;
    VkImageView m_prefilteredImageView = VK_NULL_HANDLE;
    VkSampler m_prefilteredSampler = VK_NULL_HANDLE;
    VkImage m_brdfLutImage = VK_NULL_HANDLE;
    VkDeviceMemory m_brdfLutImageMemory = VK_NULL_HANDLE;
    VkImageView m_brdfLutImageView = VK_NULL_HANDLE;
    VkSampler m_brdfLutSampler = VK_NULL_HANDLE;

    VkBuffer m_vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_vertexBufferMemory = VK_NULL_HANDLE;
    VkBuffer m_indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_indexBufferMemory = VK_NULL_HANDLE;
    std::vector<Vertex> m_vertices;
    std::vector<uint32_t> m_indices;
    uint32_t m_indexCount = 0;

    std::vector<VkBuffer> m_uniformBuffers;
    std::vector<VkDeviceMemory> m_uniformBuffersMemory;
    std::vector<void*> m_uniformBuffersMapped;
    std::vector<VkBuffer> m_materialBuffers;
    std::vector<VkDeviceMemory> m_materialBuffersMemory;
    std::vector<void*> m_materialBuffersMapped;

    VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> m_descriptorSets;

    std::array<Material, 3> m_materialPresets{};
    std::array<Material, kMaxMaterialCount> m_materialLibrary{};
    std::vector<SceneObject> m_sceneObjects;

    std::array<VkSemaphore, kMaxFramesInFlight> m_imageAvailableSemaphores{};
    std::array<VkSemaphore, kMaxFramesInFlight> m_renderFinishedSemaphores{};
    std::array<VkFence, kMaxFramesInFlight> m_inFlightFences{};
    uint32_t m_currentFrame = 0;

    bool m_framebufferResized = false;
    bool m_initialized = false;

    std::chrono::steady_clock::time_point m_startTime{};

    const std::vector<const char*> m_deviceExtensions = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    };
};

}  // namespace forge
