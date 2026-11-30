#include <ironcast/button.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace literals;

namespace {
    // A button centred in the window, 20% x 10% of it.
    struct Centred : Widget {
        Button button = {"Click me", this};

        Centred() {
            center();
            button
            .width(20_pcts)
            .height(10_pcts);
        }
    };

    // The same scene in a smaller window.
    struct SmallCentred : testing::SceneTest<Centred> {
        WindowConfig config() const override {
            auto config = SceneTest::config();
            config.width = 400;
            config.height = 300;
            return config;
        }
    };

    // Yoga rounds to whole pixels.
    constexpr float slack = 1.0f;
    // For widths that aren't whole pixels: Yoga rounds widgets with a measure function (buttons) up.
    constexpr float roundingSlack = 2.0f;

    constexpr float editorPadding = 10.0f;
    constexpr float editorGap = 8.0f;
    constexpr float toolbarHeight = 30.0f;
    constexpr float toolButtonWidth = 80.0f;
    constexpr float toolSpacing = 4.0f;

    // A toolbar of fixed-size buttons above a content area that takes the rest of the window, inside padding.
    struct Editor : Widget {
        Widget toolbar = {"toolbar", this};
        Button open = {"Open", &toolbar};
        Button save = {"Save", &toolbar};
        Button close = {"Close", &toolbar};
        Widget content = {"content", this};
        Button canvas = {"Canvas", &content};

        Editor() {
            column(editorGap);
            padding(editorPadding);
            toolbar.row(toolSpacing).height(toolbarHeight);
            open.width(toolButtonWidth).height(toolbarHeight);
            save.width(toolButtonWidth).height(toolbarHeight);
            close.width(toolButtonWidth).height(toolbarHeight);
            // Basis 0: Yoga doesn't shrink by default, so a basis taken from the canvas would overflow.
            content.flex_basis(0).flex_grow(1);
            canvas.fill_parent();
        }
    };

    // Three columns sharing the width 1:2:1. No basis of their own (flex_basis 0), so the ratio is exact.
    struct Columns : Widget {
        Button left = {"Left", this};
        Button middle = {"Middle", this};
        Button right = {"Right", this};

        Columns() {
            row();
            left.flex_basis(0).flex_grow(1).height(100_pcts);
            middle.flex_basis(0).flex_grow(2).height(100_pcts);
            right.flex_basis(0).flex_grow(1).height(100_pcts);
        }
    };
}

IRONCAST_TEST(Centred, "layout", "button_size") {
    REQUIRE(scene().width() > 0);
    REQUIRE(scene().height() > 0);
    const auto& button = scene().button;
    CHECK_NEAR(button.width(), scene().width() * 0.2f, slack);
    CHECK_NEAR(button.height(), scene().height() * 0.1f, slack);
    CHECK_NEAR(button.drawn_max().x - button.drawn_min().x, button.width(), slack);
    CHECK_NEAR(button.drawn_max().y - button.drawn_min().y, button.height(), slack);
}

IRONCAST_TEST(Centred, "layout", "button_centred") {
    const auto& button = scene().button;
    CHECK_NEAR(button.x() + button.width() / 2, scene().width() / 2, slack);
    CHECK_NEAR(button.y() + button.height() / 2, scene().height() / 2, slack);
    // The drawn centre, relative to the root.
    const ImVec2 origin = scene().drawn_min();
    CHECK_NEAR((button.drawn_min().x + button.drawn_max().x) / 2 - origin.x, scene().width() / 2, slack);
    CHECK_NEAR((button.drawn_min().y + button.drawn_max().y) / 2 - origin.y, scene().height() / 2, slack);
}

// Drawn where the layout put it: ImGui's item matches the button's Yoga box.
IRONCAST_TEST(Centred, "layout", "button_drawn") {
    const auto& button = scene().button;
    const ImVec2 min = button.drawn_min();
    const ImVec2 max = button.drawn_max();
    CHECK_NEAR(max.x - min.x, button.width(), slack);
    CHECK_NEAR(max.y - min.y, button.height(), slack);
    // Positions are relative to the parent, the root here.
    CHECK_NEAR(min.x - scene().drawn_min().x, button.x(), slack);
    CHECK_NEAR(min.y - scene().drawn_min().y, button.y(), slack);
}

// Steps across frames: each width change is laid out and drawn by the next frames.
IRONCAST_TEST_CO(Centred, "layout", "button_resized") {
    auto& button = scene().button;

    button.width(50_pcts);
    co_await frames(2);
    CHECK_NEAR(button.width(), scene().width() * 0.5f, slack);
    CHECK_NEAR(button.drawn_max().x - button.drawn_min().x, button.width(), slack);

    button.width(10_pcts);
    co_await frames(2);
    CHECK_NEAR(button.width(), scene().width() * 0.1f, slack);
    CHECK_NEAR(button.drawn_max().x - button.drawn_min().x, button.width(), slack);
}

// Nested containers: padding, gaps, a fixed-height row and a growing area, laid out and drawn as expected.
IRONCAST_TEST(Editor, "layout", "toolbar_and_content") {
    const auto& s = scene();
    const float innerWidth = s.width() - 2 * editorPadding;

    // The toolbar: inside the padding, the full inner width, its fixed height.
    CHECK_NEAR(s.toolbar.x(), editorPadding, slack);
    CHECK_NEAR(s.toolbar.y(), editorPadding, slack);
    CHECK_NEAR(s.toolbar.width(), innerWidth, slack);
    CHECK_NEAR(s.toolbar.height(), toolbarHeight, slack);

    // Its buttons side by side, toolSpacing apart, each drawn at its box. Positions are relative to the
    // window (the nearest origin), not the toolbar.
    const Button* buttons[] = {&s.open, &s.save, &s.close};
    for (size_t i = 0; i < std::size(buttons); ++i) {
        const Button& button = *buttons[i];
        const float offset = static_cast<float>(i) * (toolButtonWidth + toolSpacing);
        CHECK_NEAR(button.x(), s.toolbar.x() + offset, slack);
        CHECK_NEAR(button.y(), s.toolbar.y(), slack);
        CHECK_NEAR(button.drawn_max().x - button.drawn_min().x, toolButtonWidth, slack);
        CHECK_NEAR(button.drawn_max().y - button.drawn_min().y, toolbarHeight, slack);
        CHECK_NEAR(button.drawn_min().x - s.toolbar.drawn_min().x, offset, slack);
        CHECK_NEAR(button.drawn_min().y - s.toolbar.drawn_min().y, 0.0f, slack);
    }

    // The content: below the toolbar and the gap, taking the rest of the height.
    CHECK_NEAR(s.content.x(), editorPadding, slack);
    CHECK_NEAR(s.content.y(), editorPadding + toolbarHeight + editorGap, slack);
    CHECK_NEAR(s.content.width(), innerWidth, slack);
    CHECK_NEAR(s.content.height(), s.height() - 2 * editorPadding - toolbarHeight - editorGap, slack);

    // The canvas fills the content and is drawn over all of it.
    CHECK_NEAR(s.canvas.width(), s.content.width(), slack);
    CHECK_NEAR(s.canvas.height(), s.content.height(), slack);
    CHECK_NEAR(s.canvas.drawn_min().x, s.content.drawn_min().x, slack);
    CHECK_NEAR(s.canvas.drawn_min().y, s.content.drawn_min().y, slack);
    CHECK_NEAR(s.canvas.drawn_max().x - s.canvas.drawn_min().x, s.content.width(), slack);
    CHECK_NEAR(s.canvas.drawn_max().y - s.canvas.drawn_min().y, s.content.height(), slack);
}

// flex_grow shares, changed at run time: 1:2:1, then equal thirds, then halves once a column is hidden.
IRONCAST_TEST_CO(Columns, "layout", "flex_grow_changed") {
    auto& s = scene();
    const float width = s.width();

    CHECK_NEAR(s.left.width(), width / 4, slack);
    CHECK_NEAR(s.middle.width(), width / 2, slack);
    CHECK_NEAR(s.right.width(), width / 4, slack);
    // Adjacent, together the full width.
    CHECK_NEAR(s.middle.x(), s.left.x() + s.left.width(), slack);
    CHECK_NEAR(s.right.x(), s.middle.x() + s.middle.width(), slack);
    CHECK_NEAR(s.right.x() + s.right.width(), width, slack);
    CHECK_NEAR(s.middle.drawn_max().x - s.middle.drawn_min().x, s.middle.width(), slack);

    s.middle.flex_grow(1);
    co_await frames(2);
    CHECK_NEAR(s.left.width(), width / 3, roundingSlack);
    CHECK_NEAR(s.middle.width(), width / 3, roundingSlack);
    CHECK_NEAR(s.right.width(), width / 3, roundingSlack);
    CHECK_NEAR(s.middle.drawn_max().x - s.middle.drawn_min().x, s.middle.width(), slack);

    s.right.display(YGDisplayNone);
    co_await frames(2);
    CHECK_NEAR(s.left.width(), width / 2, slack);
    CHECK_NEAR(s.middle.width(), width / 2, slack);
    CHECK_NEAR(s.middle.x() + s.middle.width(), width, slack);
    CHECK_NEAR(s.middle.drawn_max().x - s.middle.drawn_min().x, s.middle.width(), slack);
}

IRONCAST_TEST(SmallCentred, "layout", "small_window") {
    const auto& button = scene().button;
    CHECK(scene().width() <= 400);
    CHECK(scene().height() <= 300);
    CHECK_NEAR(button.width(), scene().width() * 0.2f, slack);
    CHECK_NEAR(button.drawn_max().x - button.drawn_min().x, button.width(), slack);
    CHECK_NEAR(button.drawn_max().y - button.drawn_min().y, button.height(), slack);
}
