# VulkanForge

VulkanForge is a small 3D game-engine starter built around Vulkan, GLFW, and GLM.

What is included:

- Vulkan instance/device/swapchain setup
- Render pass, graphics pipeline, depth buffer, and resize-safe swapchain recreation
- Vertex/index buffers populated from a glTF scene or fallback demo geometry
- Uniform buffers for camera + model animation
- glTF-driven metallic-roughness PBR material system with per-object material indices, Cook-Torrance shading, tangent-space normal mapping, procedural skybox, irradiance/prefilter IBL cubemaps, BRDF LUT, tone mapping, and gamma correction
- Procedural checker texture, sampler, and descriptor sets
- A demo scene driven by `MetalRoughSpheresNoTextures.glb`, push-constant transforms, and lit materials

## Build

Run:

```powershell
Set-Location C:\Users\now\Projects\VulkanForge
.\scripts\build.ps1
```

Binary:

```text
C:\Users\now\Projects\VulkanForge\build\VulkanForge.exe
```

Included sample asset:

```text
C:\Users\now\Projects\VulkanForge\assets\MetalRoughSpheresNoTextures\MetalRoughSpheresNoTextures.glb
```

## Next ideas

- ECS and scene graph
- GLTF loading
- Materials and PBR
- ImGui editor
- Input/action system
- Audio and scripting
