#include <array>
#include <vector>

#include <imgui_internal.h>

#include <ironcast/coloredit.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;
    // Far enough to reach past either end of a component's range.
    constexpr float farAway = 3000.0f;
    using Rgb = std::array<float, 3>;
    using Rgba = std::array<float, 4>;

    // Colours that record every value their callback gets, and unsized ones for the natural size.
    struct ColorEdits : Widget {
        std::vector<Rgb> changes;
        std::vector<Rgba> swatchChanges;
        // No label: the centre is in the middle (green) field.
        ColorEdit<3> rgb = {"##rgb", this};
        // Only the swatch: the centre is on it.
        ColorEdit<> swatch = {"##swatch", this};
        ColorEdit<> plain = {"OK", this};
        ColorEdit<> hidden = {"OK##hidden", this};
        ColorEdit<> bare = {"##bare", this};

        ColorEdits() {
            // Not stretched across the column: each one keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
            rgb.width(400);
            rgb.set_callback([this](const Rgb& value) { changes.push_back(value); });
            swatch.set_flags(ImGuiColorEditFlags_NoInputs);
            swatch.set_callback([this](const Rgba& value) { swatchChanges.push_back(value); });
        }
    };

    bool popup_open() {
        return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
    }
}

// Unsized: a default-width field plus the label, one frame high, drawn at that size. Text after "##" doesn't
// count; no label, a narrower field; only the swatch, a square.
IRONCAST_TEST(ColorEdits, "coloredit", "natural_size") {
    const auto& s = scene();
    for (const ColorEdit<>* color : {&s.plain, &s.hidden, &s.bare, &s.swatch}) {
        CHECK(color->width() > 0);
        CHECK_NEAR(color->height(), s.plain.height(), slack);
        CHECK_NEAR(color->drawn_max().x - color->drawn_min().x, color->width(), slack);
        CHECK_NEAR(color->drawn_max().y - color->drawn_min().y, color->height(), slack);
    }
    CHECK_NEAR(s.hidden.width(), s.plain.width(), slack);
    CHECK(s.bare.width() < s.plain.width());
    CHECK_NEAR(s.swatch.width(), s.swatch.height(), slack);
}

// set_flags() measures again: without the label, as wide as one that has none.
IRONCAST_TEST_CO(ColorEdits, "coloredit", "no_label_flag") {
    auto& s = scene();
    s.plain.set_flags(ImGuiColorEditFlags_NoLabel);
    co_await frames(2);
    CHECK_NEAR(s.plain.width(), s.bare.width(), slack);
    CHECK_NEAR(s.plain.drawn_max().x - s.plain.drawn_min().x, s.plain.width(), slack);
}

IRONCAST_TEST(ColorEdits, "coloredit", "opaque_black_by_default") {
    const auto& s = scene();
    CHECK(s.rgb.value() == (Rgb{0.0f, 0.0f, 0.0f}));
    CHECK(s.plain.value() == (Rgba{0.0f, 0.0f, 0.0f, 1.0f}));
    CHECK(s.changes.empty());
}

// Dragging a field changes only its component, within 0..1.
IRONCAST_TEST_CO(ColorEdits, "coloredit", "drag_component") {
    auto& s = scene();
    co_await drag(s.rgb, {40.0f, 0.0f});
    CHECK(s.rgb.value()[1] > 0.0f);
    CHECK(s.rgb.value()[1] < 1.0f);
    REQUIRE(!s.changes.empty());
    CHECK(s.changes.back() == s.rgb.value());

    co_await drag(s.rgb, {farAway, 0.0f});
    CHECK(s.rgb.value() == (Rgb{0.0f, 1.0f, 0.0f}));
    co_await drag(s.rgb, {-farAway, 0.0f});
    CHECK(s.rgb.value() == (Rgb{0.0f, 0.0f, 0.0f}));
}

// A double click turns the field into a text box: 0..255 typed, 0..1 stored.
IRONCAST_TEST_CO(ColorEdits, "coloredit", "double_click_types_value") {
    auto& s = scene();
    co_await double_click(s.rgb);
    co_await type(s.rgb, "51");
    co_await press(s.rgb, ImGuiKey_Enter);
    CHECK_NEAR(s.rgb.value()[1], 0.2f, 0.001f);
    REQUIRE(!s.changes.empty());
    CHECK(s.changes.back() == s.rgb.value());
}

// set_value() changes the value without calling the callback, and it is kept across frames.
IRONCAST_TEST_CO(ColorEdits, "coloredit", "set_value") {
    auto& s = scene();
    s.rgb.set_value({0.25f, 0.5f, 0.75f});
    co_await frames(2);
    CHECK(s.rgb.value() == (Rgb{0.25f, 0.5f, 0.75f}));
    CHECK(s.changes.empty());
}

// Clicking the swatch opens the picker; a click in its colour square changes the colour. Escape closes it.
IRONCAST_TEST_CO(ColorEdits, "coloredit", "picker") {
    auto& s = scene();
    CHECK(!popup_open());
    co_await click(s.swatch);
    REQUIRE(popup_open());
    CHECK(s.swatchChanges.empty());
    // A frame for the popup to be placed.
    co_await frames(2);

    // The picker isn't a widget. Its colour square starts at the popup's padding and is about 12 frames wide.
    const ImGuiWindow* popup = ImGui::GetCurrentContext()->OpenPopupStack[0].Window;
    REQUIRE(popup != nullptr);
    const float inside = ImGui::GetFrameHeight() * 3.0f;
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(popup->Pos.x + inside, popup->Pos.y + inside);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    co_await frames(4);
    CHECK(s.swatch.value() != (Rgba{0.0f, 0.0f, 0.0f, 1.0f}));
    CHECK_EQ(s.swatch.value()[3], 1.0f);
    REQUIRE(!s.swatchChanges.empty());
    CHECK(s.swatchChanges.back() == s.swatch.value());

    co_await press(s.swatch, ImGuiKey_Escape);
    CHECK(!popup_open());
}

// Disabled: no drag, no picker; enabled again, both work.
IRONCAST_TEST_CO(ColorEdits, "coloredit", "disabled") {
    auto& s = scene();
    s.rgb.set_enabled(false);
    s.swatch.set_enabled(false);
    co_await drag(s.rgb, {40.0f, 0.0f});
    co_await click(s.swatch);
    CHECK(s.rgb.value() == (Rgb{0.0f, 0.0f, 0.0f}));
    CHECK(s.changes.empty());
    CHECK(!popup_open());

    s.rgb.set_enabled(true);
    s.swatch.set_enabled(true);
    co_await drag(s.rgb, {40.0f, 0.0f});
    CHECK(s.rgb.value()[1] > 0.0f);
    co_await click(s.swatch);
    CHECK(popup_open());
}
