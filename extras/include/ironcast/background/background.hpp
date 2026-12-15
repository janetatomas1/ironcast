#pragma once

#include <cstdint>
#include <functional>
#include <unordered_map>

#include <function2/function2.hpp>
#include <imgui.h>

#include <ironcast/plugin.hpp>

namespace ironcast {
    class Image;
    class Window;
}

namespace ironcast::background {
    // Draws a window's background each frame, with the window's rectangle: above the theme's WindowBg and the
    // background image, below every widget.
    using Painter = fu2::unique_function<void(ImDrawList& list, ImVec2 min, ImVec2 max)>;

    // Window backgrounds: an image drawn stretched over the window, and a painter drawn over it, both below every
    // widget. The defaults apply to every window without its own. Add it with
    // app.add_plugin<ironcast::background::Background>().
    class Background : public Plugin {
        struct WindowState {
            // Its own image instead of the default one.
            bool ownImage = false;
            const Image* image = nullptr;
            float opacity = 1.0f;
            // The image texture was made from, so a changed image gets a new texture.
            const Image* uploaded = nullptr;
            ImTextureID texture = ImTextureID_Invalid;
            // Its own painter instead of one from the default factory.
            bool ownPainter = false;
            Painter painter;
        };

        Ironcast* app_ = nullptr;
        // By window id. Entries may exist before the window is created, from the per-window setters.
        std::unordered_map<uint64_t, WindowState> windows_;
        const Image* image_ = nullptr;
        float opacity_ = 1.0f;
        std::function<Painter()> painterFactory_;

        void attach(Window& window);
        void draw(Window& window, ImDrawList& list, ImVec2 min, ImVec2 max);

    public:
        Background() = default;
        // Frees the textures of the windows still open.
        ~Background() override;

        void install(Ironcast& app) override;
        // Default image of every window without its own; nullptr = none. Below opacity 1 the theme's WindowBg
        // shows through. Use an image from Ironcast::add_image(); it must stay alive while set.
        void set_image(const Image* image, float opacity = 1.0f);
        // This window's own image, instead of the default; nullptr = no image.
        void set_image(const Window& window, const Image* image, float opacity = 1.0f);
        // Makes the painter of every window without its own, open or created later. Painters keep per-window
        // state, so each window gets its own from the factory. Empty = none.
        void set_painter(std::function<Painter()> factory);
        // This window's own painter, instead of the default; empty = none.
        void set_painter(const Window& window, Painter painter);
    };
}
