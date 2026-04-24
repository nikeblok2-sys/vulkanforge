#include "Application.h"

#include "VulkanRenderer.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stdexcept>

namespace forge {

namespace {
void framebufferResizeCallback(GLFWwindow* window, int width, int height) {
    auto* renderer = static_cast<VulkanRenderer*>(glfwGetWindowUserPointer(window));
    if (renderer != nullptr) {
        renderer->notifyFramebufferResized(width, height);
    }
}
}  // namespace

Application::Application() {
    initWindow();
    initRenderer();
}

Application::~Application() {
    cleanup();
}

void Application::run() {
    mainLoop();
}

void Application::initWindow() {
    if (glfwInit() != GLFW_TRUE) {
        throw std::runtime_error("Failed to initialize GLFW.");
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    m_window = glfwCreateWindow(m_width, m_height, "VulkanForge", nullptr, nullptr);
    if (m_window == nullptr) {
        throw std::runtime_error("Failed to create window.");
    }
}

void Application::initRenderer() {
    m_renderer = new VulkanRenderer();
    m_renderer->initialize(m_window);
    glfwSetWindowUserPointer(m_window, m_renderer);
    glfwSetFramebufferSizeCallback(m_window, framebufferResizeCallback);
}

void Application::mainLoop() {
    while (!glfwWindowShouldClose(m_window)) {
        glfwPollEvents();
        m_renderer->drawFrame();
    }

    m_renderer->waitIdle();
}

void Application::cleanup() {
    if (m_renderer != nullptr) {
        delete m_renderer;
        m_renderer = nullptr;
    }

    if (m_window != nullptr) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }

    glfwTerminate();
}

}  // namespace forge
