#include <vector>

#include <ironcast/checkbox.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // A checkbox that records every value its callback gets, and unsized ones with and without a label.
    struct Checkboxes : Widget {
        std::vector<bool> changes;
        Checkbox checkbox = {"Enabled", [this](bool value) { changes.push_back(value); }, this};
        Checkbox plain = {"OK", nullptr, this};
        Checkbox hidden = {"OK##hidden", nullptr, this};
        Checkbox bare = {"##bare", nullptr, this};

        Checkboxes() {
            // Not stretched across the column: each checkbox keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
        }
    };
}

// Unsized: a square plus the label, drawn at that size. Text after "##" doesn't count; no label, just the square.
IRONCAST_TEST(Checkboxes, "checkbox", "natural_size") {
    const auto& s = scene();
    for (const Checkbox* checkbox : {&s.plain, &s.hidden, &s.bare}) {
        CHECK(checkbox->width() > 0);
        CHECK_NEAR(checkbox->drawn_max().x - checkbox->drawn_min().x, checkbox->width(), slack);
        CHECK_NEAR(checkbox->drawn_max().y - checkbox->drawn_min().y, checkbox->height(), slack);
    }
    CHECK_NEAR(s.hidden.width(), s.plain.width(), slack);
    CHECK(s.plain.width() > s.plain.height());
    CHECK_NEAR(s.bare.width(), s.bare.height(), slack);
}

IRONCAST_TEST(Checkboxes, "checkbox", "unchecked_by_default") {
    CHECK(!scene().checkbox.value());
    CHECK(scene().changes.empty());
}

// Each click flips the value, and the callback gets the new one.
IRONCAST_TEST_CO(Checkboxes, "checkbox", "click_toggles") {
    auto& s = scene();
    co_await click(s.checkbox);
    CHECK(s.checkbox.value());
    REQUIRE_EQ(s.changes.size(), size_t{1});
    CHECK(s.changes[0]);

    co_await click(s.checkbox);
    CHECK(!s.checkbox.value());
    REQUIRE_EQ(s.changes.size(), size_t{2});
    CHECK(!s.changes[1]);
}

// set_value() changes the value without calling the callback; a click then flips from the new value.
IRONCAST_TEST_CO(Checkboxes, "checkbox", "set_value") {
    auto& s = scene();
    s.checkbox.set_value(true);
    co_await frames(2);
    CHECK(s.checkbox.value());
    CHECK(s.changes.empty());

    co_await click(s.checkbox);
    CHECK(!s.checkbox.value());
    REQUIRE_EQ(s.changes.size(), size_t{1});
    CHECK(!s.changes[0]);
}

// Without a callback a click still toggles.
IRONCAST_TEST_CO(Checkboxes, "checkbox", "no_callback") {
    auto& s = scene();
    CHECK(!s.plain.callback());
    co_await click(s.plain);
    CHECK(s.plain.value());
}

// Disabled: clicks are ignored; enabled again, they toggle.
IRONCAST_TEST_CO(Checkboxes, "checkbox", "disabled") {
    auto& s = scene();
    s.checkbox.set_enabled(false);
    co_await click(s.checkbox);
    CHECK(!s.checkbox.value());
    CHECK(s.changes.empty());

    s.checkbox.set_enabled(true);
    co_await click(s.checkbox);
    CHECK(s.checkbox.value());
    CHECK_EQ(s.changes.size(), size_t{1});
}

// Focused, Space toggles it. A click hides ImGui's keyboard cursor: Up shows it again (the checkbox is the
// top one, so focus stays on it).
IRONCAST_TEST_CO(Checkboxes, "checkbox", "keyboard") {
    auto& s = scene();
    co_await click(s.checkbox);
    REQUIRE(s.checkbox.value());
    co_await press(s.checkbox, ImGuiKey_UpArrow);
    CHECK(s.checkbox.value());
    co_await press(s.checkbox, ImGuiKey_Space);
    CHECK(!s.checkbox.value());
    CHECK_EQ(s.changes.size(), size_t{2});
}
