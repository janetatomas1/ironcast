#include <imgui.h>

#include <ironcast/inspector/inspector.hpp>
#include <ironcast/ironcast.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>
#include <ironcast/window.hpp>

using namespace ironcast;
using namespace ironcast::testing;
using ironcast::inspector::Inspector;

namespace {
    // An empty scene in an app with the inspector plugin.
    struct Inspected : SceneTest<Widget> {
        void setup(Ironcast& app) override {
            app.add_plugin<Inspector>();
            SceneTest::setup(app);
        }

        [[nodiscard]] Window& window() const {
            return *Ironcast::current().get_window(window_id());
        }
    };
}

// F12 opens the inspector and closes it again; set_open() does the same.
IRONCAST_TEST_CO(Inspected, "inspector", "toggle") {
    Inspector* inspector = Ironcast::current().plugin<Inspector>();
    CHECK(inspector != nullptr);
    if (inspector == nullptr) {
        co_return;
    }
    CHECK(!inspector->is_open(window()));
    co_await press(scene(), ImGuiKey_F12);
    CHECK(inspector->is_open(window()));
    co_await press(scene(), ImGuiKey_F12);
    CHECK(!inspector->is_open(window()));

    inspector->set_open(window(), true);
    CHECK(inspector->is_open(window()));
    inspector->set_open(window(), false);
    CHECK(!inspector->is_open(window()));
}
