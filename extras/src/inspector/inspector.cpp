#include <imgui.h>

#include <ironcast/ironcast.hpp>
#include <ironcast/window.hpp>

#include "ironcast/inspector/inspector.hpp"
#include "overlay.hpp"

namespace ironcast::inspector {
    Inspector::Inspector() = default;
    Inspector::~Inspector() = default;

    void Inspector::install(Ironcast& app) {
        for (size_t i = 0; i < app.window_count(); ++i) {
            attach(*app.get_window_at(i));
        }
        add_connection(app.on_window_add().connect([this](Window& window) { attach(window); }));
        add_connection(app.on_window_remove().connect([this](Window& window) { open_.erase(window.id()); }));
    }

    void Inspector::attach(Window& window) {
        // on_draw runs after the root widget's ImGui window has ended, in this window's ImGui context.
        add_connection(window.on_draw().connect([this, &window] { update(window); }));
    }

    void Inspector::update(Window& window) {
        if (ImGui::IsKeyPressed(ImGuiKey_F12, false)) {
            set_open(window, !is_open(window));
        }
        const auto it = open_.find(window.id());
        if (it != open_.end() && window.root_widget() != nullptr && !it->second->update(*window.root_widget())) {
            open_.erase(it);
        }
    }

    void Inspector::set_open(const Window& window, bool open) {
        if (!open) {
            open_.erase(window.id());
        } else if (!open_.contains(window.id())) {
            open_.emplace(window.id(), std::make_unique<Overlay>());
        }
    }

    bool Inspector::is_open(const Window& window) const {
        return open_.contains(window.id());
    }
}
