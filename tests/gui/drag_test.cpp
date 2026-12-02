#include <array>
#include <vector>

#include <ironcast/drag.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // Drags that record every value their callback gets, unsized ones for the natural size, and a vector.
    struct Drags : Widget {
        std::vector<int> ints;
        DragInt<> integer = {"Count", this};
        DragFloat<> real = {"Gain", this};
        DragFloat<> plain = {"OK", this};
        DragFloat<> hidden = {"OK##hidden", this};
        DragFloat<> bare = {"##bare", this};
        DragFloat<3> vector = {"Position", this};

        Drags() {
            // Not stretched across the column: each drag keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
            integer.width(300);
            integer.set_callback([this](const int& value) { ints.push_back(value); });
            real.width(300);
            vector.width(450);
        }
    };
}

// Unsized: a default-width field plus the label, one frame high, drawn at that size. Text after "##" doesn't
// count; no label, a narrower field.
IRONCAST_TEST(Drags, "drag", "natural_size") {
    const auto& s = scene();
    for (const DragFloat<>* drag : {&s.plain, &s.hidden, &s.bare}) {
        CHECK(drag->width() > 0);
        CHECK_NEAR(drag->height(), s.plain.height(), slack);
        CHECK_NEAR(drag->drawn_max().x - drag->drawn_min().x, drag->width(), slack);
        CHECK_NEAR(drag->drawn_max().y - drag->drawn_min().y, drag->height(), slack);
    }
    CHECK_NEAR(s.hidden.width(), s.plain.width(), slack);
    CHECK(s.bare.width() < s.plain.width());
}

// Defaults: 0, speed 1 (int) or 0.01 (float), unbounded.
IRONCAST_TEST(Drags, "drag", "defaults") {
    const auto& s = scene();
    CHECK_EQ(s.integer.value(), 0);
    CHECK_EQ(s.integer.speed(), 1.0f);
    CHECK(!s.integer.min());
    CHECK(!s.integer.max());
    CHECK_EQ(s.real.value(), 0.0f);
    CHECK_NEAR(s.real.speed(), 0.01f, 1e-6f);
    CHECK(s.vector.value() == (std::array<float, 3>{0.0f, 0.0f, 0.0f}));
}

// Right raises, left lowers, by about speed per pixel; unbounded, it goes below 0. A click alone doesn't change it.
IRONCAST_TEST_CO(Drags, "drag", "drag_changes_value") {
    auto& s = scene();
    co_await click(s.integer);
    CHECK_EQ(s.integer.value(), 0);

    co_await drag(s.integer, {40.0f, 0.0f});
    const int raised = s.integer.value();
    CHECK(raised > 20);
    CHECK(raised <= 40);
    REQUIRE(!s.ints.empty());
    CHECK_EQ(s.ints.back(), raised);

    co_await drag(s.integer, {-100.0f, 0.0f});
    CHECK(s.integer.value() < 0);
}

// Twice the speed, about twice the change for the same drag.
IRONCAST_TEST_CO(Drags, "drag", "speed") {
    auto& s = scene();
    co_await drag(s.integer, {40.0f, 0.0f});
    const int once = s.integer.value();
    s.integer.set_value(0).set_speed(2.0f);
    co_await drag(s.integer, {40.0f, 0.0f});
    CHECK_NEAR(static_cast<float>(s.integer.value()), 2.0f * static_cast<float>(once), 2.0f);
}

// With a range, dragging stops at its ends; cleared, it doesn't.
IRONCAST_TEST_CO(Drags, "drag", "range") {
    auto& s = scene();
    s.integer.set_range(-5, 5);
    REQUIRE(s.integer.min());
    CHECK_EQ(*s.integer.min(), -5);
    co_await drag(s.integer, {100.0f, 0.0f});
    CHECK_EQ(s.integer.value(), 5);
    co_await drag(s.integer, {-200.0f, 0.0f});
    CHECK_EQ(s.integer.value(), -5);

    s.integer.clear_range();
    co_await drag(s.integer, {-100.0f, 0.0f});
    CHECK(s.integer.value() < -5);
}

// set_value() changes the value without calling the callback, and it is kept across frames.
IRONCAST_TEST_CO(Drags, "drag", "set_value") {
    auto& s = scene();
    s.integer.set_value(42);
    s.vector.set_value({1.0f, 2.0f, 3.0f});
    co_await frames(2);
    CHECK_EQ(s.integer.value(), 42);
    CHECK(s.vector.value() == (std::array<float, 3>{1.0f, 2.0f, 3.0f}));
    CHECK(s.ints.empty());
}

// A double click turns the field into a text box with the value selected: typing replaces it, Enter applies it.
IRONCAST_TEST_CO(Drags, "drag", "double_click_types_value") {
    auto& s = scene();
    co_await double_click(s.integer);
    co_await type(s.integer, "42");
    co_await press(s.integer, ImGuiKey_Enter);
    CHECK_EQ(s.integer.value(), 42);
    REQUIRE(!s.ints.empty());
    CHECK_EQ(s.ints.back(), 42);
}

// Components split the field: the centre is the middle one, so only it changes.
IRONCAST_TEST_CO(Drags, "drag", "vector_component") {
    auto& s = scene();
    co_await drag(s.vector, {50.0f, 0.0f});
    CHECK_EQ(s.vector.value()[0], 0.0f);
    CHECK(s.vector.value()[1] > 0.0f);
    CHECK_EQ(s.vector.value()[2], 0.0f);
}

// Disabled: dragging changes nothing; enabled again, it does.
IRONCAST_TEST_CO(Drags, "drag", "disabled") {
    auto& s = scene();
    s.integer.set_enabled(false);
    co_await drag(s.integer, {40.0f, 0.0f});
    CHECK_EQ(s.integer.value(), 0);
    CHECK(s.ints.empty());

    s.integer.set_enabled(true);
    co_await drag(s.integer, {40.0f, 0.0f});
    CHECK(s.integer.value() > 0);
}
