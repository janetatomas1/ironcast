
#pragma once

#include <memory>
#include <string>
#include <SDL3/SDL.h>
#include <function2/function2.hpp>
#include <imgui.h>

#include "ironcast/windowconfig.hpp"
#include "ironcast/theme.hpp"
#include "ironcast/image.hpp"


namespace ironcast {
    class Window;
    class Widget;

    class GPUBackend;
    // Makes the backend of a new window; see Ironcast::set_backend_factory().
    using BackendFactory = fu2::unique_function<std::unique_ptr<GPUBackend>(const WindowConfig& config)>;

    // The per-window platform and GPU part of a Window: SDL window, GPU and ImGui contexts, theme, fonts,
    // textures and icon. Subclasses implement one graphics API (opengl::Backend, sdlgpu::Backend): its context, the ImGui renderer
    // backend, textures and presenting; the protected helpers do the rest.
    class GPUBackend {
    protected:
        SDL_Window* handle_ = nullptr;
        ImGuiContext* imguiContext_ = nullptr;
        Window *window_;
        WindowConfig config_;
        // Display content scale the theme's sizes are multiplied by.
        float scale_ = 1.0f;
        // The theme font this window's atlas borrows, to tell when the theme's font changes.
        const Font* font_ = nullptr;
        ImFont* imFont_ = nullptr;
        const Image* icon_ = nullptr;

        // Logs message as critical and aborts. For setup failures (window, context, renderer), which have to
        // stop the app even where IRONCAST_DEBUG_ASSERT is compiled out (release builds, Emscripten).
        [[noreturn]] static void fail(const std::string &message);
        // Sets scale_, creates handle_ with config_.sdlFlags | apiFlags (e.g. SDL_WINDOW_OPENGL), applies
        // windowState, registers the window for event routing, then centres and shows it.
        void create_window(SDL_WindowFlags apiFlags);
        // Creates this window's ImGui context, sets up ImGuiIO and applies the app's theme.
        // Call before initialising the ImGui SDL3 and renderer backends.
        void create_context();
        // Shuts down ImGui's SDL3 backend and destroys the context. Call after the renderer backend's shutdown.
        void destroy_context();
        // One frame of UI, after the renderer backend's NewFrame: starts the ImGui frame, lays out and renders
        // the root widget in an ImGui window filling the SDL window, and ends with ImGui::Render(). The
        // subclass then draws ImGui::GetDrawData() and presents.
        void build_frame(Widget *rootWidget);

    public:
        GPUBackend(const WindowConfig &config);
        virtual ~GPUBackend() = default;
        virtual void init() = 0;
        // Draws one frame: the root widget in an ImGui window filling the SDL window.
        virtual void update(Widget *rootWidget) = 0;
        virtual void destroy() = 0;
        // Hands the event to this window's ImGui SDL3 backend.
        virtual void process_event(const SDL_Event& event);
        // Makes this window's GPU and ImGui contexts the current ones. The default sets only the ImGui context;
        // backends with a GPU context switch theirs, then call it.
        virtual void make_current();
        void set_window(Window *window);
        // Copies the theme into the current ImGui context, scaled; call make_current() first.
        void apply_theme(const Theme &theme);
        // A texture of image's pixels in this window's GPU context, for ImGui (ImDrawList::AddImage,
        // ImGui::Image), or ImTextureID_Invalid on failure. Call with this window's contexts current: inside its
        // frame (a widget's show(), Window::on_draw()) or after make_current(). Textures still alive when the
        // window is destroyed are freed with it. The default has no texture support.
        virtual ImTextureID create_texture(const Image& image);
        // Frees a texture from create_texture(); ImTextureID_Invalid is ignored. Same context rule.
        virtual void destroy_texture(ImTextureID texture);
        [[nodiscard]] const Image* icon() const;
        // Applied now if the window exists, else remembered for Window::init(). SDL copies the pixels.
        void set_icon(const Image* image);
        Window* window();
        [[nodiscard]] SDL_Window* handle() const;
        void maximize();
        void minimize();
        void set_size(int width, int height);
        void set_title(const std::string& title);
        [[nodiscard]] const std::string& title() const;
        [[nodiscard]] int height() const;
        [[nodiscard]] int width() const;
    };
}
