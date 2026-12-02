#include <array>
#include <vector>

#include <ironcast/slider.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;
    // Far enough to reach past either end of any slider in the window.
    constexpr float farAway = 3000.0f;

    // Sliders that record every value their callback gets, and unsized ones for the natural size.
    struct Sliders : Widget {
        std::vector<int> ints;
        std::vector<float> floats;
        SliderInt<> integer = {"Volume", this};
        SliderFloat<> real = {"Gain", this};
        SliderFloat<> plain = {"OK", this};
        SliderFloat<> hidden = {"OK##hidden", this};
        SliderFloat<> bare = {"##bare", this};
        SliderFloat<3> vector = {"Position", this};

        Sliders() {
            // Not stretched across the column: each slider keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
            integer.width(400);
            integer.set_callback([this](const int& value) { ints.push_back(value); });
            real.width(400);
            real.set_callback([this](const float& value) { floats.push_back(value); });
        }
    };
}

// Unsized: a default-width field plus the label, one frame high, drawn at that size. Text after "##" doesn't
// count; no label, a narrower slider; components share the field.
IRONCAST_TEST(Sliders, "slider", "natural_size") {
    const auto& s = scene();
    const Widget* sliders[] = {&s.plain, &s.hidden, &s.bare, &s.vector};
    for (const Widget* slider : sliders) {
        CHECK(slider->width() > 0);
        CHECK_NEAR(slider->height(), s.plain.height(), slack);
        CHECK_NEAR(slider->drawn_max().x - slider->drawn_min().x, slider->width(), slack);
        CHECK_NEAR(slider->drawn_max().y - slider->drawn_min().y, slider->height(), slack);
    }
    CHECK_NEAR(s.hidden.width(), s.plain.width(), slack);
    CHECK(s.bare.width() < s.plain.width());
}

// Defaults: 0, in 0..100 (int) or 0..1 (float).
IRONCAST_TEST(Sliders, "slider", "defaults") {
    const auto& s = scene();
    CHECK_EQ(s.integer.value(), 0);
    CHECK_EQ(s.integer.min(), 0);
    CHECK_EQ(s.integer.max(), 100);
    CHECK_EQ(s.real.value(), 0.0f);
    CHECK_EQ(s.real.min(), 0.0f);
    CHECK_EQ(s.real.max(), 1.0f);
    CHECK(s.vector.value() == (std::array<float, 3>{0.0f, 0.0f, 0.0f}));
}

// A click sets the value under the mouse; dragging right from there raises it.
IRONCAST_TEST_CO(Sliders, "slider", "drag_right_raises") {
    auto& s = scene();
    co_await click(s.integer);
    const int clicked = s.integer.value();
    CHECK(clicked > 0);
    CHECK(clicked < 100);

    co_await drag(s.integer, {50.0f, 0.0f});
    CHECK(s.integer.value() > clicked);
    REQUIRE(!s.ints.empty());
    CHECK_EQ(s.ints.back(), s.integer.value());
}

// Dragged past either end, the value stops at the range.
IRONCAST_TEST_CO(Sliders, "slider", "clamped_to_range") {
    auto& s = scene();
    co_await drag(s.real, {farAway, 0.0f});
    CHECK_EQ(s.real.value(), 1.0f);
    co_await drag(s.real, {-farAway, 0.0f});
    CHECK_EQ(s.real.value(), 0.0f);
    REQUIRE(!s.floats.empty());
    CHECK_EQ(s.floats.back(), 0.0f);
}

// A custom range is the new pair of ends.
IRONCAST_TEST_CO(Sliders, "slider", "set_range") {
    auto& s = scene();
    s.integer.set_range(10, 20);
    CHECK_EQ(s.integer.min(), 10);
    CHECK_EQ(s.integer.max(), 20);

    co_await drag(s.integer, {farAway, 0.0f});
    CHECK_EQ(s.integer.value(), 20);
    co_await drag(s.integer, {-farAway, 0.0f});
    CHECK_EQ(s.integer.value(), 10);
}

// set_value() changes the value without calling the callback, and it is kept across frames.
IRONCAST_TEST_CO(Sliders, "slider", "set_value") {
    auto& s = scene();
    s.integer.set_value(42);
    s.vector.set_value({0.25f, 0.5f, 0.75f});
    co_await frames(2);
    CHECK_EQ(s.integer.value(), 42);
    CHECK(s.vector.value() == (std::array<float, 3>{0.25f, 0.5f, 0.75f}));
    CHECK(s.ints.empty());
}

// Disabled: dragging changes nothing; enabled again, it does.
IRONCAST_TEST_CO(Sliders, "slider", "disabled") {
    auto& s = scene();
    s.integer.set_enabled(false);
    co_await drag(s.integer, {farAway, 0.0f});
    CHECK_EQ(s.integer.value(), 0);
    CHECK(s.ints.empty());

    s.integer.set_enabled(true);
    co_await drag(s.integer, {farAway, 0.0f});
    CHECK_EQ(s.integer.value(), 100);
}
