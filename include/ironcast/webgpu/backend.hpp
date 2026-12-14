#pragma once

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <utility>

#include <webgpu/webgpu_cpp.h>

#include "ironcast/gpubackend.hpp"

namespace ironcast::webgpu {
    // WebGPU settings of a Backend; set through Ironcast::set_backend_factory(), shared by every window it makes.
    struct BackendConfig {
        // API Dawn should use (Vulkan, Metal, D3D12, ...); Undefined lets Dawn pick. Ignored in the browser.
        wgpu::BackendType backendType = wgpu::BackendType::Undefined;
        wgpu::PowerPreference powerPreference = wgpu::PowerPreference::HighPerformance;
        // Immediate matches opengl::Backend's swap interval 0, but not every surface supports it; Fifo always works.
        wgpu::PresentMode presentMode = wgpu::PresentMode::Immediate;
        // Passed to ImGui_ImplWGPU_InitInfo::PipelineMultisampleState.count.
        uint32_t msaaSamples = 1;
    };

    // Instance, adapter and device, shared by every window this backend type makes.
    struct SharedDevice;

    // WebGPU backend (Dawn natively, the browser's WebGPU on Emscripten): a surface and ImGui context per window.
    class Backend: public GPUBackend {
        BackendConfig gpuConfig_;
        std::shared_ptr<SharedDevice> shared_;
        wgpu::Surface surface_;
        wgpu::SurfaceConfiguration surfaceConfig_;
        // From create_texture(), by ImGui id (the view's handle), with the texture the view keeps alive.
        std::unordered_map<ImTextureID, std::pair<wgpu::Texture, wgpu::TextureView>> textures_;

    public:
        Backend(const WindowConfig &config = {}, const BackendConfig &gpuConfig = {});
        void init() override;
        void update(Widget *rootWidget) override;
        void destroy() override;
        ImTextureID create_texture(const Image& image) override;
        void destroy_texture(ImTextureID texture) override;
        // Shared by every window this backend type makes. Call it after init().
        [[nodiscard]] const wgpu::Device& device() const;
        // A new RGBA8Unorm texture with TextureBinding usage holding image's pixels. The upload is queued before
        // this returns; failures go to the uncaptured-error log.
        [[nodiscard]] wgpu::Texture upload_texture(const Image& image);
    };
}
