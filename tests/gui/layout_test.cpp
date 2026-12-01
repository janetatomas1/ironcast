#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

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

    constexpr float tileWidth = 100.0f;
    constexpr float tileHeight = 40.0f;
    constexpr size_t tileCount = 7;

    // Fixed-size tiles in a wrapping row: as many per line as fit, the rest on the lines below.
    struct Tiles : Widget {
        std::vector<std::unique_ptr<Button>> tiles;

        Tiles() {
            row(10).flex_wrap(YGWrapWrap);
            for (size_t i = 0; i < tileCount; ++i) {
                auto& tile = *tiles.emplace_back(std::make_unique<Button>(std::to_string(i + 1), this));
                tile.width(tileWidth).height(tileHeight);
            }
        }
    };

    // Tiles in a 400 px wide window, so they wrap.
    struct NarrowTiles : testing::SceneTest<Tiles> {
        WindowConfig config() const override {
            auto config = SceneTest::config();
            config.width = 400;
            config.height = 300;
            return config;
        }
    };

    constexpr float badgeInset = 10.0f;

    // Constraints and absolute positioning: a banner capped by max_width and centred, a square from
    // aspect_ratio inside margins, and a badge pinned to the top-right corner out of the flow.
    struct Dashboard : Widget {
        Button banner = {"Banner", this};
        Button square = {"Square", this};
        Button badge = {"Badge", this};

        Dashboard() {
            column();
            banner.height(40).max_width(600).width(100_pcts).align_self(YGAlignCenter);
            square.height(100).aspect_ratio(1.0f).margin(15).align_self(YGAlignFlexStart);
            badge.position_type(YGPositionTypeAbsolute)
                .position(badgeInset, YGEdgeRight)
                .position(badgeInset, YGEdgeTop)
                .width(50)
                .height(20);
        }
    };

    constexpr float itemWidth = 100.0f;
    constexpr float itemHeight = 40.0f;

    // Three fixed-size buttons in a row that fills the window, for justify_content / align_items.
    struct Aligned : Widget {
        Button a = {"A", this};
        Button b = {"B", this};
        Button c = {"C", this};

        Aligned() {
            row();
            a.width(itemWidth).height(itemHeight);
            b.width(itemWidth).height(itemHeight);
            c.width(itemWidth).height(itemHeight);
        }
    };

    // Where justify puts item i of count, with free the space left over in the row (as in CSS).
    float justified_x(YGJustify justify, size_t i, size_t count, float free) {
        const auto index = static_cast<float>(i);
        const auto n = static_cast<float>(count);
        switch (justify) {
            case YGJustifyCenter: return free / 2 + index * itemWidth;
            case YGJustifyFlexEnd: return free + index * itemWidth;
            case YGJustifySpaceBetween: return index * (itemWidth + free / (n - 1));
            case YGJustifySpaceAround: return free / n / 2 + index * (itemWidth + free / n);
            case YGJustifySpaceEvenly: return free / (n + 1) + index * (itemWidth + free / (n + 1));
            default: return index * itemWidth;
        }
    }

    constexpr float itemBasis = 300.0f;
    constexpr float firstMinWidth = 260.0f;

    // Three buttons whose bases (3 x 300) overflow the window, all allowed to shrink.
    struct Shrinking : Widget {
        Button first = {"First", this};
        Button second = {"Second", this};
        Button third = {"Third", this};

        Shrinking() {
            row();
            first.flex_basis(itemBasis).flex_shrink(1);
            second.flex_basis(itemBasis).flex_shrink(1);
            third.flex_basis(itemBasis).flex_shrink(1);
        }
    };

    // Shrinking in a 600 px wide window, narrower than the bases.
    struct NarrowShrinking : testing::SceneTest<Shrinking> {
        WindowConfig config() const override {
            auto config = SceneTest::config();
            config.width = 600;
            config.height = 200;
            return config;
        }
    };

    constexpr float headerHeight = 50.0f;
    constexpr float footerHeight = 30.0f;
    constexpr float sidebarWidth = 200.0f;

    // The "holy grail": a header and footer around a row of a fixed sidebar, a growing main area and an aside
    // a quarter of the width.
    struct HolyGrail : Widget {
        Button header = {"Header", this};
        Widget body = {"body", this};
        Button sidebar = {"Sidebar", &body};
        Button main = {"Main", &body};
        Button aside = {"Aside", &body};
        Button footer = {"Footer", this};

        HolyGrail() {
            column();
            header.height(headerHeight).width(100_pcts);
            body.row().flex_basis(0).flex_grow(1);
            sidebar.width(sidebarWidth).height(100_pcts);
            main.flex_basis(0).flex_grow(1).height(100_pcts);
            aside.width(25_pcts).height(100_pcts);
            footer.height(footerHeight).width(100_pcts);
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

// flex_wrap: tiles fill each line left to right, gap apart, and wrap; a smaller gap fits more per line.
IRONCAST_TEST_CO(NarrowTiles, "layout", "wrapping_rows") {
    auto& s = scene();

    // Every tile on its line and column for this gap, drawn at its size.
    auto check_grid = [&s](float gap) {
        const auto perLine = static_cast<size_t>((s.width() + gap) / (tileWidth + gap));
        REQUIRE(perLine >= 1);
        REQUIRE(perLine < tileCount);   // the test is only meaningful if they wrap
        for (size_t i = 0; i < tileCount; ++i) {
            const Button& tile = *s.tiles[i];
            const auto column = static_cast<float>(i % perLine);
            const auto line = static_cast<float>(i / perLine);
            CHECK_NEAR(tile.x(), column * (tileWidth + gap), slack);
            CHECK_NEAR(tile.y(), line * (tileHeight + gap), slack);
            CHECK_NEAR(tile.drawn_max().x - tile.drawn_min().x, tileWidth, slack);
            CHECK_NEAR(tile.drawn_max().y - tile.drawn_min().y, tileHeight, slack);
        }
    };

    check_grid(10);
    s.gap(0);
    co_await frames(2);
    check_grid(0);
}

// max_width, align_self, aspect_ratio, margins and an absolutely positioned badge; then a tighter cap.
IRONCAST_TEST_CO(Dashboard, "layout", "constraints_and_absolute") {
    auto& s = scene();
    const float width = s.width();

    // The banner: capped at 600 and centred.
    const float bannerWidth = std::min(width, 600.0f);
    CHECK_NEAR(s.banner.width(), bannerWidth, slack);
    CHECK_NEAR(s.banner.x(), (width - bannerWidth) / 2, slack);
    CHECK_NEAR(s.banner.y(), 0.0f, slack);

    // The square: as wide as it is high, inside its margins, below the banner.
    CHECK_NEAR(s.square.width(), 100.0f, slack);
    CHECK_NEAR(s.square.height(), 100.0f, slack);
    CHECK_NEAR(s.square.x(), 15.0f, slack);
    CHECK_NEAR(s.square.y(), 40.0f + 15.0f, slack);

    // The badge: out of the flow, pinned to the top-right corner, drawn there.
    CHECK_NEAR(s.badge.x(), width - badgeInset - 50.0f, slack);
    CHECK_NEAR(s.badge.y(), badgeInset, slack);
    CHECK_NEAR(s.badge.drawn_min().x - s.drawn_min().x, s.badge.x(), slack);
    CHECK_NEAR(s.badge.drawn_min().y - s.drawn_min().y, s.badge.y(), slack);
    CHECK_NEAR(s.badge.drawn_max().x - s.badge.drawn_min().x, 50.0f, slack);

    // A tighter cap: still centred, and nothing else moves.
    s.banner.max_width(200);
    co_await frames(2);
    CHECK_NEAR(s.banner.width(), 200.0f, slack);
    CHECK_NEAR(s.banner.x(), (width - 200.0f) / 2, slack);
    CHECK_NEAR(s.banner.drawn_max().x - s.banner.drawn_min().x, 200.0f, slack);
    CHECK_NEAR(s.square.y(), 40.0f + 15.0f, slack);
    CHECK_NEAR(s.badge.x(), width - badgeInset - 50.0f, slack);
}

// Every justify_content across the row (with items centred vertically), then every align_items down it.
IRONCAST_TEST_CO(Aligned, "layout", "justify_and_align") {
    auto& s = scene();
    const Button* items[] = {&s.a, &s.b, &s.c};
    const float free = s.width() - std::size(items) * itemWidth;
    REQUIRE(free > 0);

    s.align_items(YGAlignCenter);
    const YGJustify justifies[] = {
        YGJustifyFlexStart, YGJustifyCenter, YGJustifyFlexEnd,
        YGJustifySpaceBetween, YGJustifySpaceAround, YGJustifySpaceEvenly,
    };
    for (const YGJustify justify : justifies) {
        s.justify_content(justify);
        co_await frames(2);
        for (size_t i = 0; i < std::size(items); ++i) {
            const Button& item = *items[i];
            // Fractional gaps: Yoga rounds widgets with a measure function up.
            CHECK_NEAR(item.x(), justified_x(justify, i, std::size(items), free), roundingSlack);
            CHECK_NEAR(item.y(), (s.height() - itemHeight) / 2, roundingSlack);
            CHECK_NEAR(item.drawn_min().x - s.drawn_min().x, item.x(), slack);
        }
    }

    s.justify_content(YGJustifyFlexStart);
    const std::pair<YGAlign, float> aligns[] = {
        {YGAlignFlexStart, 0.0f},
        {YGAlignCenter, (s.height() - itemHeight) / 2},
        {YGAlignFlexEnd, s.height() - itemHeight},
    };
    for (const auto& [align, y] : aligns) {
        s.align_items(align);
        co_await frames(2);
        for (const Button* item : items) {
            CHECK_NEAR(item->y(), y, roundingSlack);
            CHECK_NEAR(item->height(), itemHeight, slack);
            CHECK_NEAR(item->drawn_min().y - s.drawn_min().y, item->y(), slack);
        }
    }
}

// Overflowing bases shrink equally; a min_width then holds one at its minimum and the others share the rest.
IRONCAST_TEST_CO(NarrowShrinking, "layout", "shrink_with_min_width") {
    auto& s = scene();
    const float width = s.width();
    // Only meaningful if the bases overflow and the minimum is above an equal share.
    REQUIRE(width < 3 * itemBasis);
    REQUIRE(width / 3 < firstMinWidth);

    CHECK_NEAR(s.first.width(), width / 3, roundingSlack);
    CHECK_NEAR(s.second.width(), width / 3, roundingSlack);
    CHECK_NEAR(s.third.width(), width / 3, roundingSlack);
    CHECK_NEAR(s.third.x() + s.third.width(), width, slack);

    s.first.min_width(firstMinWidth);
    co_await frames(2);
    CHECK_NEAR(s.first.width(), firstMinWidth, slack);
    CHECK_NEAR(s.second.width(), (width - firstMinWidth) / 2, roundingSlack);
    CHECK_NEAR(s.third.width(), (width - firstMinWidth) / 2, roundingSlack);
    CHECK_NEAR(s.third.x() + s.third.width(), width, slack);
    CHECK_NEAR(s.first.drawn_max().x - s.first.drawn_min().x, firstMinWidth, slack);
}

// Header, footer and a three-column body; hiding the sidebar gives its width to the main area only.
IRONCAST_TEST_CO(HolyGrail, "layout", "holy_grail") {
    auto& s = scene();
    const float width = s.width();
    const float bodyHeight = s.height() - headerHeight - footerHeight;
    const float asideWidth = width / 4;
    REQUIRE(width - sidebarWidth - asideWidth > 0);

    CHECK_NEAR(s.header.y(), 0.0f, slack);
    CHECK_NEAR(s.header.width(), width, slack);
    CHECK_NEAR(s.footer.y(), s.height() - footerHeight, slack);
    CHECK_NEAR(s.footer.width(), width, slack);
    CHECK_NEAR(s.body.y(), headerHeight, slack);
    CHECK_NEAR(s.body.height(), bodyHeight, slack);

    // The columns, relative to the window: side by side, the full body height, drawn at their boxes.
    CHECK_NEAR(s.sidebar.x(), 0.0f, slack);
    CHECK_NEAR(s.sidebar.width(), sidebarWidth, slack);
    CHECK_NEAR(s.main.x(), sidebarWidth, slack);
    CHECK_NEAR(s.main.width(), width - sidebarWidth - asideWidth, roundingSlack);
    CHECK_NEAR(s.aside.x(), width - asideWidth, roundingSlack);
    CHECK_NEAR(s.aside.width(), asideWidth, roundingSlack);
    for (const Button* column : {&s.sidebar, &s.main, &s.aside}) {
        CHECK_NEAR(column->y(), headerHeight, slack);
        CHECK_NEAR(column->height(), bodyHeight, slack);
        CHECK_NEAR(column->drawn_min().x - s.drawn_min().x, column->x(), slack);
        CHECK_NEAR(column->drawn_max().y - column->drawn_min().y, bodyHeight, slack);
    }

    // Without the sidebar the main area starts at the left edge; the aside keeps its quarter.
    s.sidebar.display(YGDisplayNone);
    co_await frames(2);
    CHECK_NEAR(s.main.x(), 0.0f, slack);
    CHECK_NEAR(s.main.width(), width - asideWidth, roundingSlack);
    CHECK_NEAR(s.aside.width(), asideWidth, roundingSlack);
    CHECK_NEAR(s.aside.x(), width - asideWidth, roundingSlack);
    CHECK_NEAR(s.main.drawn_max().x - s.main.drawn_min().x, s.main.width(), slack);
}

// Reversed main axes: row-reverse fills from the right, column-reverse from the bottom, and a row in a
// right-to-left direction mirrors like row-reverse.
IRONCAST_TEST_CO(Aligned, "layout", "reversed_directions") {
    auto& s = scene();
    constexpr float gap = 10.0f;
    const Button* items[] = {&s.a, &s.b, &s.c};
    s.gap(gap);

    // Item i placed from the far end: the first item at the end, the others before it, gap apart.
    auto from_right = [&](size_t i) {
        return s.width() - static_cast<float>(i + 1) * itemWidth - static_cast<float>(i) * gap;
    };

    s.flex_direction(YGFlexDirectionRowReverse);
    co_await frames(2);
    for (size_t i = 0; i < std::size(items); ++i) {
        CHECK_NEAR(items[i]->x(), from_right(i), slack);
        CHECK_NEAR(items[i]->drawn_min().x - s.drawn_min().x, items[i]->x(), slack);
    }

    s.flex_direction(YGFlexDirectionColumnReverse);
    co_await frames(2);
    for (size_t i = 0; i < std::size(items); ++i) {
        const float y = s.height() - static_cast<float>(i + 1) * itemHeight - static_cast<float>(i) * gap;
        CHECK_NEAR(items[i]->x(), 0.0f, slack);
        CHECK_NEAR(items[i]->y(), y, slack);
        CHECK_NEAR(items[i]->drawn_min().y - s.drawn_min().y, y, slack);
    }

    s.flex_direction(YGFlexDirectionRow).direction(YGDirectionRTL);
    co_await frames(2);
    for (size_t i = 0; i < std::size(items); ++i) {
        CHECK_NEAR(items[i]->x(), from_right(i), slack);
        CHECK_NEAR(items[i]->y(), 0.0f, slack);
        CHECK_NEAR(items[i]->drawn_min().x - s.drawn_min().x, items[i]->x(), slack);
    }
}

IRONCAST_TEST(SmallCentred, "layout", "small_window") {
    const auto& button = scene().button;
    CHECK(scene().width() <= 400);
    CHECK(scene().height() <= 300);
    CHECK_NEAR(button.width(), scene().width() * 0.2f, slack);
    CHECK_NEAR(button.drawn_max().x - button.drawn_min().x, button.width(), slack);
    CHECK_NEAR(button.drawn_max().y - button.drawn_min().y, button.height(), slack);
}
