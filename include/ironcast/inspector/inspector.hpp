#pragma once

#include <cstdint>
#include <memory>
#include <unordered_map>

#include <ironcast/plugin.hpp>

namespace ironcast {
    class Window;
}

namespace ironcast::inspector {
    class Overlay;

    // Devtools-like widget inspector for every window of the app, toggled with F12 or set_open():
    // the widget tree, the selected widget's computed layout and flex properties, and its Yoga box
    // drawn over the app. Add it with app.add_plugin<ironcast::inspector::Inspector>().
    class Inspector : public Plugin {
        // By window id; an entry exists while that window's inspector is open.
        std::unordered_map<uint64_t, std::unique_ptr<Overlay>> open_;

        void attach(Window& window);
        void update(Window& window);

    public:
        Inspector();
        ~Inspector() override;

        void install(Ironcast& app) override;
        void set_open(const Window& window, bool open);
        [[nodiscard]] bool is_open(const Window& window) const;
    };
}
