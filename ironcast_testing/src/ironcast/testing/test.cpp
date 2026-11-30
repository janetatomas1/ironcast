#include "ironcast/testing/test.hpp"

#include "ironcast/assert.hpp"
#include "ironcast/ironcast.hpp"
#include "ironcast/nullbackend.hpp"
#include "ironcast/window.hpp"
#include "ironcast/opengl/backend.hpp"

namespace ironcast::testing {
    const std::string& Test::name() const {
        return name_;
    }

    BackendFactory Test::backend() const {
        return [](const WindowConfig& config) {
            return std::make_unique<opengl::Backend>(config);
        };
    }

    void Test::setup(Ironcast&) {
        start();
    }

    void Test::start(uint64_t delay) {
        IRONCAST_DEBUG_ASSERT(start_ != nullptr, "Test::start called outside a run, or twice");
        auto start = std::move(start_);
        start_ = nullptr;
        start(delay);
    }

    Task Test::run() {
        body();
        co_return;
    }

    void Test::after(uint64_t frames, fu2::unique_function<void()> step) {
        IRONCAST_DEBUG_ASSERT(after_ != nullptr, "Test::after called outside a run");
        after_(frames, std::move(step));
    }

    void WindowTest::setup(Ironcast& app) {
        auto window = std::make_unique<Window>(app.make_backend(config()));
        Window* raw = window.get();
        windowId_ = window->id();

        windowAdded_ = app.on_window_add().connect([this](Window& added) {
            // Ids are unique, so this matches once.
            if (added.id() == windowId_) {
                start(settleFrames);
            }
        });

        app.add_window(std::move(window));
        raw->set_root_widget(make_scene());
    }

    WindowConfig WindowTest::config() const {
        // Fixed size, not maximized, so results don't depend on the machine.
        WindowConfig config;
        config.width = 1280;
        config.height = 720;
        config.title = name();
        config.windowState = WindowState::NORMAL;
        return config;
    }

    uint64_t WindowTest::window_id() const {
        return windowId_;
    }
}
