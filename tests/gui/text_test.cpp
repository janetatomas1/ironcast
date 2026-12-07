#include <imgui.h>

#include <ironcast/testing/testing.hpp>
#include <ironcast/text.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;
    constexpr const char* sentence = "The quick brown fox jumps over the lazy dog";

    // Unsized texts, a two-line one, and a long one squeezed into a narrow width.
    struct Texts : Widget {
        Text line = {"Hello", this};
        Text hashes = {"Hello##world", this};
        Text empty = {"", this};
        Text lines = {"a\nb", this};
        Text wrapped = {sentence, this};

        Texts() {
            // Not stretched across the column: each text keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
            wrapped.width(120);
        }
    };
}

// Unsized: as wide as the text, one line high, drawn at that size.
IRONCAST_TEST(Texts, "text", "natural_size") {
    const auto& s = scene();
    CHECK_NEAR(s.line.width(), ImGui::CalcTextSize("Hello").x, slack);
    CHECK_NEAR(s.line.height(), ImGui::GetFontSize(), slack);
    CHECK_NEAR(s.line.drawn_max().x - s.line.drawn_min().x, s.line.width(), slack);
    CHECK_NEAR(s.line.drawn_max().y - s.line.drawn_min().y, s.line.height(), slack);
}

// "##" is shown as is, so it counts towards the width.
IRONCAST_TEST(Texts, "text", "hashes_shown") {
    const auto& s = scene();
    CHECK_NEAR(s.hashes.width(), ImGui::CalcTextSize("Hello##world", nullptr, false).x, slack);
    CHECK(s.hashes.width() > s.line.width());
}

// Empty: no width, still one line high.
IRONCAST_TEST(Texts, "text", "empty") {
    const auto& s = scene();
    CHECK_NEAR(s.empty.width(), 0.0f, slack);
    CHECK_NEAR(s.empty.height(), ImGui::GetFontSize(), slack);
}

// A newline adds a line.
IRONCAST_TEST(Texts, "text", "newlines") {
    const auto& s = scene();
    CHECK_NEAR(s.lines.height(), 2.0f * ImGui::GetFontSize(), slack);
    CHECK_NEAR(s.lines.drawn_max().y - s.lines.drawn_min().y, s.lines.height(), slack);
}

// With a width, it wraps there: several lines, measured as drawn, none wider than the width.
IRONCAST_TEST(Texts, "text", "wraps_at_width") {
    const auto& s = scene();
    CHECK_NEAR(s.wrapped.width(), 120.0f, slack);
    CHECK(s.wrapped.height() > 2.0f * ImGui::GetFontSize() - slack);
    CHECK_NEAR(s.wrapped.height(), ImGui::CalcTextSize(sentence, nullptr, false, 120.0f).y, slack);
    CHECK(s.wrapped.drawn_max().x - s.wrapped.drawn_min().x <= s.wrapped.width() + slack);
    CHECK_NEAR(s.wrapped.drawn_max().y - s.wrapped.drawn_min().y, s.wrapped.height(), slack);
}

// Wider, fewer lines: the height follows the width.
IRONCAST_TEST_CO(Texts, "text", "height_follows_width") {
    auto& s = scene();
    const float narrow = s.wrapped.height();
    s.wrapped.width(400);
    co_await frames(2);
    CHECK(s.wrapped.height() < narrow);
    CHECK_NEAR(s.wrapped.height(), ImGui::CalcTextSize(sentence, nullptr, false, 400.0f).y, slack);
}

// set_title() changes the text, and the size follows.
IRONCAST_TEST_CO(Texts, "text", "set_title") {
    auto& s = scene();
    s.line.set_title("Hello, world");
    co_await frames(2);
    CHECK_EQ(s.line.title(), std::string("Hello, world"));
    CHECK_NEAR(s.line.width(), ImGui::CalcTextSize("Hello, world").x, slack);
    CHECK_NEAR(s.line.drawn_max().x - s.line.drawn_min().x, s.line.width(), slack);
}
