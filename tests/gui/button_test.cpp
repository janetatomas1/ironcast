#include <imgui_internal.h>

#include <memory>

#include <ironcast/button.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // A button that counts its clicks, and two unsized buttons whose labels look the same.
    struct Buttons : Widget {
        int clicks = 0;
        Button button = {"Click me", [this] { ++clicks; }, this};
        Button plain = {"OK", this};
        Button hidden = {"OK##hidden", this};

        Buttons() {
            // Not stretched across the column: each button keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
        }
    };

    // A button that can be destroyed during the test.
    struct Temporary : Widget {
        std::unique_ptr<Button> button = std::make_unique<Button>("Temporary", this);
    };
}

// Unsized: measured from its label, and drawn at that size. Text after "##" doesn't count.
IRONCAST_TEST(Buttons, "button", "natural_size") {
    const auto& s = scene();
    CHECK(s.plain.width() > 0);
    CHECK(s.plain.height() > 0);
    CHECK_NEAR(s.plain.drawn_max().x - s.plain.drawn_min().x, s.plain.width(), slack);
    CHECK_NEAR(s.plain.drawn_max().y - s.plain.drawn_min().y, s.plain.height(), slack);
    CHECK_NEAR(s.hidden.width(), s.plain.width(), slack);
    // A longer label, a wider button.
    CHECK(s.button.width() > s.plain.width());
}

IRONCAST_TEST_CO(Buttons, "button", "click_runs_callback") {
    auto& s = scene();
    co_await click(s.button);
    CHECK_EQ(s.clicks, 1);
    co_await click(s.button);
    CHECK_EQ(s.clicks, 2);
}

// Hovering, or clicking something else, doesn't click.
IRONCAST_TEST_CO(Buttons, "button", "hover_and_other_click") {
    auto& s = scene();
    co_await hover(s.button);
    CHECK_EQ(s.clicks, 0);
    co_await click(s.plain);
    CHECK_EQ(s.clicks, 0);
    co_await move_away(s.button);
    CHECK_EQ(s.clicks, 0);
}

// Only the left button clicks.
IRONCAST_TEST_CO(Buttons, "button", "right_click_ignored") {
    auto& s = scene();
    co_await click(s.button, ImGuiMouseButton_Right);
    co_await click(s.button, ImGuiMouseButton_Middle);
    CHECK_EQ(s.clicks, 0);
}

// A double click is two clicks.
IRONCAST_TEST_CO(Buttons, "button", "double_click") {
    auto& s = scene();
    co_await double_click(s.button);
    CHECK_EQ(s.clicks, 2);
}

// Disabled: clicks are ignored; enabled again, they count.
IRONCAST_TEST_CO(Buttons, "button", "disabled") {
    auto& s = scene();
    s.button.set_enabled(false);
    co_await click(s.button);
    CHECK_EQ(s.clicks, 0);

    s.button.set_enabled(true);
    co_await click(s.button);
    CHECK_EQ(s.clicks, 1);
}

// The callback runs on a later dispatch, not inside the ImGui frame that saw the click.
IRONCAST_TEST_CO(Buttons, "button", "callback_deferred") {
    auto& s = scene();
    bool insideFrame = true;
    s.button.set_callback([&insideFrame] {
        const ImGuiContext* context = ImGui::GetCurrentContext();
        insideFrame = context != nullptr && context->WithinFrameScope;
    });
    co_await click(s.button);
    CHECK(!insideFrame);
}

// set_callback replaces the callback; an empty one makes a click do nothing.
IRONCAST_TEST_CO(Buttons, "button", "callback_replaced") {
    auto& s = scene();
    int other = 0;
    s.button.set_callback([&other] { ++other; });
    co_await click(s.button);
    CHECK_EQ(s.clicks, 0);
    CHECK_EQ(other, 1);

    s.button.set_callback({});
    CHECK(!s.button.callback());
    co_await click(s.button);
    CHECK_EQ(other, 1);
}

// A fixed size wins over the label's natural size, and is drawn.
IRONCAST_TEST_CO(Buttons, "button", "fixed_size") {
    auto& s = scene();
    s.plain.width(200).height(50);
    co_await frames(2);
    CHECK_NEAR(s.plain.width(), 200.0f, slack);
    CHECK_NEAR(s.plain.height(), 50.0f, slack);
    CHECK_NEAR(s.plain.drawn_max().x - s.plain.drawn_min().x, 200.0f, slack);
    CHECK_NEAR(s.plain.drawn_max().y - s.plain.drawn_min().y, 50.0f, slack);
}

// A new title is measured again: longer is wider, and back to the old title is the old width.
IRONCAST_TEST_CO(Buttons, "button", "title_changed") {
    auto& s = scene();
    const float width = s.plain.width();

    s.plain.set_title("A much longer label");
    co_await frames(2);
    CHECK(s.plain.width() > width);
    CHECK_NEAR(s.plain.drawn_max().x - s.plain.drawn_min().x, s.plain.width(), slack);

    s.plain.set_title("OK");
    co_await frames(2);
    CHECK_NEAR(s.plain.width(), width, slack);
}

// Focused, Space and Enter press it too. ImGui takes them only while the keyboard cursor shows, and a click
// hides it: Up shows it again (the button is the top one, so focus stays on it).
IRONCAST_TEST_CO(Buttons, "button", "keyboard") {
    auto& s = scene();
    co_await click(s.button);
    REQUIRE(s.clicks == 1);
    co_await press(s.button, ImGuiKey_UpArrow);
    CHECK_EQ(s.clicks, 1);
    co_await press(s.button, ImGuiKey_Space);
    CHECK_EQ(s.clicks, 2);
    co_await press(s.button, ImGuiKey_Enter);
    CHECK_EQ(s.clicks, 3);
}

// What a button posts (as it does its callback) is dropped if the button is destroyed before it runs.
IRONCAST_TEST_CO(Temporary, "button", "destroyed_drops_callback") {
    auto& s = scene();
    bool ran = false;
    // Delay 1: posted from a running action, 0 would run in this same dispatch.
    s.button->post([&ran](Button&) { ran = true; }, 1);
    s.button.reset();
    co_await frames(2);
    CHECK(!ran);
}
