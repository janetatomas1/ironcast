#include <cstddef>
#include <vector>

#include <imgui.h>

#include <ironcast/background/background.hpp>
#include <ironcast/gpubackend.hpp>
#include <ironcast/image.hpp>
#include <ironcast/ironcast.hpp>
#include <ironcast/testing/testing.hpp>
#include <ironcast/window.hpp>

using namespace ironcast;
using namespace ironcast::testing;
using ironcast::background::Background;
using ironcast::background::Painter;

namespace {
    // What a painter saw.
    struct Calls {
        int count = 0;
        ImVec2 min;
        ImVec2 max;
    };

    Painter recorder(Calls& calls) {
        return [&calls](ImDrawList&, ImVec2 min, ImVec2 max) {
            calls.count += 1;
            calls.min = min;
            calls.max = max;
        };
    }

    // An empty scene in an app with the background plugin.
    struct Backgrounds : SceneTest<Widget> {
        void setup(Ironcast& app) override {
            app.add_plugin<Background>();
            SceneTest::setup(app);
        }

        [[nodiscard]] Window& window() const {
            return *Ironcast::current().get_window(window_id());
        }

        [[nodiscard]] Background& background() const {
            return *Ironcast::current().plugin<Background>();
        }
    };
}

// The default painter runs every frame with the window's rectangle.
IRONCAST_TEST_CO(Backgrounds, "background", "default_painter") {
    Calls calls;
    background().set_painter([&calls] { return recorder(calls); });
    co_await frames(5);
    CHECK_NEAR(calls.count, 5, 1);
    CHECK(calls.min.x == 0.0f && calls.min.y == 0.0f);
    CHECK(calls.max.x == static_cast<float>(window().backend()->width()));
    CHECK(calls.max.y == static_cast<float>(window().backend()->height()));
}

// A window's own painter replaces the default one; clearing the default leaves it.
IRONCAST_TEST_CO(Backgrounds, "background", "own_painter") {
    Calls fromDefault;
    Calls own;
    background().set_painter([&fromDefault] { return recorder(fromDefault); });
    background().set_painter(window(), recorder(own));
    background().set_painter(nullptr);
    co_await frames(3);
    CHECK(fromDefault.count == 0);
    CHECK(own.count > 0);
}

// An image is drawn without errors, and replacing or removing it is fine.
IRONCAST_TEST_CO(Backgrounds, "background", "image") {
    const Image red(2, 2, std::vector<std::byte>(16, std::byte{255}));
    const Image blue(1, 1, {std::byte{0}, std::byte{0}, std::byte{255}, std::byte{255}});
    background().set_image(&red, 0.5f);
    co_await frames(2);
    background().set_image(window(), &blue);
    co_await frames(2);
    background().set_image(nullptr);
    background().set_image(window(), nullptr);
    co_await frames(2);
    CHECK(true);
}
