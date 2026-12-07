#include <array>
#include <vector>

#include <ironcast/colorpicker.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;
    using Rgb = std::array<float, 3>;
    using Rgba = std::array<float, 4>;

    // One picker that is only the colour square, hue bar and alpha bar, and a full one.
    struct ColorPickers : Widget {
        std::vector<Rgba> changes;
        std::vector<Rgb> fullChanges;
        ColorPicker<> bars = {"##bars", this};
        ColorPicker<3> full = {"Color", this};

        ColorPickers() {
            // Not stretched across the row: each picker keeps its measured height.
            row(20).align_items(YGAlignFlexStart);
            bars.width(300);
            bars.set_flags(
                ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar
            );
            bars.set_callback([this](const Rgba& value) { changes.push_back(value); });
            full.width(400);
            full.set_callback([this](const Rgb& value) { fullChanges.push_back(value); });
        }
    };

    // The picker's parts aren't widgets: clicks at an offset from its top left corner.
    Frames click_at(Widget& widget, ImVec2 offset) {
        // Makes the widget's ImGui context current.
        hover(widget);
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(widget.drawn_min().x + offset.x, widget.drawn_min().y + offset.y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        return {5};
    }

    void check_drawn_at_size(const Widget& widget) {
        CHECK_NEAR(widget.drawn_max().x - widget.drawn_min().x, widget.width(), slack);
        CHECK_NEAR(widget.drawn_max().y - widget.drawn_min().y, widget.height(), slack);
    }
}

// The height follows the width: the square takes what the bars leave.
IRONCAST_TEST_CO(ColorPickers, "colorpicker", "height_follows_width") {
    auto& s = scene();
    const float bars = 2.0f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
    CHECK_NEAR(s.bars.height(), 300.0f - bars, slack);
    check_drawn_at_size(s.bars);

    s.bars.width(200);
    co_await frames(2);
    CHECK_NEAR(s.bars.height(), 200.0f - bars, slack);
    check_drawn_at_size(s.bars);
}

// measure() mirrors ImGui's layout: whatever the flags show, it is drawn at the measured size.
IRONCAST_TEST_CO(ColorPickers, "colorpicker", "drawn_at_measured_size") {
    auto& s = scene();
    check_drawn_at_size(s.full);
    const ColorPickerFlags combinations[] = {
        ImGuiColorEditFlags_NoInputs,
        ImGuiColorEditFlags_DisplayHex,
        ImGuiColorEditFlags_NoSidePreview,
        ImGuiColorEditFlags_NoLabel,
        ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoSidePreview,
        ImGuiColorEditFlags_PickerHueWheel,
    };
    for (const ColorPickerFlags flags : combinations) {
        s.full.set_flags(flags);
        co_await frames(2);
        check_drawn_at_size(s.full);
    }

    // So narrow that the side preview is taller than the square.
    s.full.set_flags(ImGuiColorEditFlags_None).set_reference({1.0f, 0.0f, 0.0f});
    s.full.width(180);
    co_await frames(2);
    check_drawn_at_size(s.full);
}

IRONCAST_TEST(ColorPickers, "colorpicker", "opaque_black_by_default") {
    const auto& s = scene();
    CHECK(s.bars.value() == (Rgba{0.0f, 0.0f, 0.0f, 1.0f}));
    CHECK(s.full.value() == (Rgb{0.0f, 0.0f, 0.0f}));
    CHECK(!s.full.reference());
    CHECK(s.changes.empty());
}

// The middle of the square is half saturation and half brightness: with the red hue, (0.5, 0.25, 0.25).
IRONCAST_TEST_CO(ColorPickers, "colorpicker", "square") {
    auto& s = scene();
    const float middle = s.bars.height() / 2;
    co_await click_at(s.bars, {middle, middle});
    const Rgba value = s.bars.value();
    CHECK_NEAR(value[0], 0.5f, 0.02f);
    CHECK_NEAR(value[1], 0.25f, 0.02f);
    CHECK_NEAR(value[2], 0.25f, 0.02f);
    CHECK_EQ(value[3], 1.0f);
    REQUIRE(!s.changes.empty());
    CHECK(s.changes.back() == value);
}

// The middle of the hue bar turns red into cyan; the middle of the alpha bar halves only the alpha.
IRONCAST_TEST_CO(ColorPickers, "colorpicker", "hue_and_alpha_bars") {
    auto& s = scene();
    s.bars.set_value({1.0f, 0.0f, 0.0f, 1.0f});
    co_await frames(2);
    const float square = s.bars.height();
    const float bar = ImGui::GetFrameHeight();
    const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;

    co_await click_at(s.bars, {square + spacing + bar / 2, square / 2});
    CHECK_NEAR(s.bars.value()[0], 0.0f, 0.03f);
    CHECK_NEAR(s.bars.value()[1], 1.0f, 0.03f);
    CHECK_NEAR(s.bars.value()[2], 1.0f, 0.03f);
    CHECK_EQ(s.bars.value()[3], 1.0f);

    const Rgba before = s.bars.value();
    co_await click_at(s.bars, {square + 2 * spacing + bar * 1.5f, square / 2});
    CHECK_NEAR(s.bars.value()[3], 0.5f, 0.02f);
    CHECK_NEAR(s.bars.value()[1], before[1], 0.01f);
    REQUIRE(!s.changes.empty());
    CHECK(s.changes.back() == s.bars.value());
}

// set_value() changes the value without calling the callback, and it is kept across frames.
IRONCAST_TEST_CO(ColorPickers, "colorpicker", "set_value") {
    auto& s = scene();
    s.bars.set_value({0.25f, 0.5f, 0.75f, 0.5f});
    s.full.set_value({0.25f, 0.5f, 0.75f});
    co_await frames(2);
    CHECK(s.bars.value() == (Rgba{0.25f, 0.5f, 0.75f, 0.5f}));
    CHECK(s.full.value() == (Rgb{0.25f, 0.5f, 0.75f}));
    CHECK(s.changes.empty());
    CHECK(s.fullChanges.empty());
}

// Clicking the "Original" preview restores the reference colour.
IRONCAST_TEST_CO(ColorPickers, "colorpicker", "reference") {
    auto& s = scene();
    const Rgb original = {1.0f, 0.5f, 0.0f};
    s.full.set_reference(original);
    co_await frames(2);
    REQUIRE(s.full.reference());
    CHECK(s.full.value() == (Rgb{0.0f, 0.0f, 0.0f}));

    // Right of the square: the label, the current colour, "Original", then the original colour.
    const float frame = ImGui::GetFrameHeight();
    const float y = 2 * ImGui::GetFontSize() + 2 * frame + 3 * ImGui::GetStyle().ItemSpacing.y + frame;
    co_await click_at(s.full, {s.full.width() - 1.5f * frame, y});
    CHECK(s.full.value() == original);
    REQUIRE_EQ(s.fullChanges.size(), size_t{1});
    CHECK(s.fullChanges[0] == original);

    s.full.clear_reference();
    co_await frames(2);
    CHECK(!s.full.reference());
    check_drawn_at_size(s.full);
}

// Disabled: a click changes nothing; enabled again, it does.
IRONCAST_TEST_CO(ColorPickers, "colorpicker", "disabled") {
    auto& s = scene();
    const float middle = s.bars.height() / 2;
    s.bars.set_enabled(false);
    co_await click_at(s.bars, {middle, middle});
    CHECK(s.bars.value() == (Rgba{0.0f, 0.0f, 0.0f, 1.0f}));
    CHECK(s.changes.empty());

    s.bars.set_enabled(true);
    co_await click_at(s.bars, {middle, middle});
    CHECK(s.bars.value()[0] > 0.0f);
}
