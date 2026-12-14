#include <ironcast/gpubackend.hpp>
#include <ironcast/image.hpp>
#include <ironcast/ironcast.hpp>
#include <ironcast/window.hpp>

#include "ironcast/background/background.hpp"

namespace ironcast::background {
    Background::~Background() {
        if (app_ == nullptr) {
            return;
        }
        for (size_t i = 0; i < app_->window_count(); ++i) {
            Window* window = app_->get_window_at(i);
            const auto it = windows_.find(window->id());
            if (it != windows_.end() && it->second.texture != ImTextureID_Invalid) {
                window->backend()->make_current();
                window->backend()->destroy_texture(it->second.texture);
            }
        }
    }

    void Background::install(Ironcast& app) {
        app_ = &app;
        for (size_t i = 0; i < app.window_count(); ++i) {
            attach(*app.get_window_at(i));
        }
        add_connection(app.on_window_add().connect([this](Window& window) { attach(window); }));
        // The backend frees the window's texture with it.
        add_connection(app.on_window_remove().connect([this](Window& window) { windows_.erase(window.id()); }));
    }

    void Background::attach(Window& window) {
        WindowState& state = windows_[window.id()];
        if (!state.ownPainter && painterFactory_) {
            state.painter = painterFactory_();
        }
        add_connection(window.on_draw_background().connect([this, &window](ImDrawList& list, ImVec2 min, ImVec2 max) {
            draw(window, list, min, max);
        }));
    }

    void Background::draw(Window& window, ImDrawList& list, ImVec2 min, ImVec2 max) {
        WindowState& state = windows_[window.id()];
        const Image* image = state.ownImage ? state.image : image_;
        const float opacity = state.ownImage ? state.opacity : opacity_;

        // Inside the window's frame, so its contexts are current.
        if (image != state.uploaded) {
            window.backend()->destroy_texture(state.texture);
            state.texture = image != nullptr ? window.backend()->create_texture(*image) : ImTextureID_Invalid;
            state.uploaded = image;
        }
        if (state.texture != ImTextureID_Invalid) {
            list.AddImage(state.texture, min, max, ImVec2(0, 0), ImVec2(1, 1), ImGui::GetColorU32(ImVec4(1, 1, 1, opacity)));
        }
        if (state.painter) {
            state.painter(list, min, max);
        }
    }

    void Background::set_image(const Image* image, float opacity) {
        image_ = image;
        opacity_ = opacity;
    }

    void Background::set_image(const Window& window, const Image* image, float opacity) {
        WindowState& state = windows_[window.id()];
        state.ownImage = true;
        state.image = image;
        state.opacity = opacity;
    }

    void Background::set_painter(std::function<Painter()> factory) {
        painterFactory_ = std::move(factory);
        for (auto& [id, state] : windows_) {
            if (!state.ownPainter) {
                state.painter = painterFactory_ ? painterFactory_() : Painter();
            }
        }
    }

    void Background::set_painter(const Window& window, Painter painter) {
        WindowState& state = windows_[window.id()];
        state.ownPainter = true;
        state.painter = std::move(painter);
    }
}
