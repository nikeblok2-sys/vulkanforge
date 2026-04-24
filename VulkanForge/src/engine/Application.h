#pragma once

struct GLFWwindow;

namespace forge {

class VulkanRenderer;

class Application {
public:
    Application();
    ~Application();

    void run();

private:
    void initWindow();
    void initRenderer();
    void mainLoop();
    void cleanup();

    GLFWwindow* m_window = nullptr;
    VulkanRenderer* m_renderer = nullptr;
    int m_width = 1600;
    int m_height = 900;
};

}  // namespace forge
