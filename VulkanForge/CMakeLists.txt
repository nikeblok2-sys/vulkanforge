cmake_minimum_required(VERSION 3.25)

project(VulkanForge VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

find_package(Vulkan REQUIRED)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)

FetchContent_MakeAvailable(glfw glm)

set(SHADER_SOURCE_DIR ${CMAKE_SOURCE_DIR}/shaders)
set(SHADER_BINARY_DIR ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADER_BINARY_DIR})

set(GLSLC_EXECUTABLE "$ENV{VULKAN_SDK}/Bin/glslc.exe")
if(NOT EXISTS "${GLSLC_EXECUTABLE}")
    message(FATAL_ERROR "glslc.exe not found. Set VULKAN_SDK before configuring.")
endif()

set(SHADERS
    ${SHADER_SOURCE_DIR}/scene.vert
    ${SHADER_SOURCE_DIR}/scene.frag
    ${SHADER_SOURCE_DIR}/skybox.vert
    ${SHADER_SOURCE_DIR}/skybox.frag
)

set(SPIRV_OUTPUTS)
foreach(SHADER ${SHADERS})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(SPIRV ${SHADER_BINARY_DIR}/${SHADER_NAME}.spv)
    add_custom_command(
        OUTPUT ${SPIRV}
        COMMAND ${GLSLC_EXECUTABLE} ${SHADER} -o ${SPIRV}
        DEPENDS ${SHADER}
        COMMENT "Compiling shader ${SHADER_NAME}"
        VERBATIM
    )
    list(APPEND SPIRV_OUTPUTS ${SPIRV})
endforeach()

add_custom_target(compile_shaders DEPENDS ${SPIRV_OUTPUTS})

add_executable(VulkanForge
    src/main.cpp
    src/engine/Application.cpp
    src/engine/Application.h
    src/engine/VulkanRenderer.cpp
    src/engine/VulkanRenderer.h
)

add_dependencies(VulkanForge compile_shaders)

target_include_directories(VulkanForge PRIVATE
    src
    third_party
)

target_compile_definitions(VulkanForge PRIVATE
    GLFW_INCLUDE_VULKAN
    GLM_FORCE_RADIANS
    GLM_FORCE_DEPTH_ZERO_TO_ONE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(VulkanForge PRIVATE
    glfw
    glm
    Vulkan::Vulkan
)

add_custom_command(TARGET VulkanForge POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${SHADER_BINARY_DIR}
        $<TARGET_FILE_DIR:VulkanForge>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:VulkanForge>/assets
)
