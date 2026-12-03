#include <cstddef>
#include <vector>

#include <ironcast/selectable.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;
    using Indices = std::vector<size_t>;

    // Three rows that record every selection their callback gets. The rows aren't widgets: a click lands on the
    // centre of the list, which is the middle row; the keyboard reaches the others.
    struct Lists : Widget {
        std::vector<Indices> changes;
        Selectable list = {[this](Indices indices) { changes.push_back(std::move(indices)); }, this};

        Lists() {
            // Not stretched across the column: the list keeps its measured width.
            column().align_items(YGAlignFlexStart);
            list.add_item("Apple").add_item("Banana").add_item("Cherry");
        }
    };
}

// Unsized: as wide as the widest label, one text line per row, drawn at that size.
IRONCAST_TEST(Lists, "selectable", "natural_size") {
    const auto& s = scene();
    REQUIRE_EQ(s.list.count(), size_t{3});
    CHECK_EQ(s.list.label(1), std::string("Banana"));
    CHECK(s.list.width() > 0);
    CHECK_NEAR(s.list.height(), 3.0f * ImGui::GetFontSize(), slack);
    CHECK_NEAR(s.list.drawn_max().x - s.list.drawn_min().x, s.list.width(), slack);
    CHECK_NEAR(s.list.drawn_max().y - s.list.drawn_min().y, s.list.height(), slack);
}

IRONCAST_TEST(Lists, "selectable", "nothing_selected_by_default") {
    CHECK(scene().list.selected().empty());
    CHECK(scene().changes.empty());
}

// A click selects that row, and the callback gets the selection.
IRONCAST_TEST_CO(Lists, "selectable", "click_selects") {
    auto& s = scene();
    co_await click(s.list);
    CHECK(s.list.selected() == (Indices{1}));
    REQUIRE_EQ(s.changes.size(), size_t{1});
    CHECK(s.changes[0] == (Indices{1}));
}

// Arrows move the selection; with Shift they extend it.
IRONCAST_TEST_CO(Lists, "selectable", "arrows") {
    auto& s = scene();
    co_await click(s.list);
    co_await press(s.list, ImGuiKey_DownArrow);
    CHECK(s.list.selected() == (Indices{2}));

    co_await press(s.list, ImGuiKey_UpArrow);
    co_await press(s.list, ImGuiMod_Shift | ImGuiKey_UpArrow);
    CHECK(s.list.selected() == (Indices{0, 1}));
}

// Ctrl+A selects all; with ClearOnEscape, Escape clears.
IRONCAST_TEST_CO(Lists, "selectable", "select_all_and_clear") {
    auto& s = scene();
    s.list.set_flags(s.list.flags() | ImGuiMultiSelectFlags_ClearOnEscape);
    co_await click(s.list);
    co_await press(s.list, ImGuiMod_Ctrl | ImGuiKey_A);
    CHECK(s.list.selected() == (Indices{0, 1, 2}));

    co_await press(s.list, ImGuiKey_Escape);
    CHECK(s.list.selected().empty());
    REQUIRE(!s.changes.empty());
    CHECK(s.changes.back().empty());
}

// SingleSelect: Ctrl+A and Shift don't select more than one.
IRONCAST_TEST_CO(Lists, "selectable", "single_select") {
    auto& s = scene();
    s.list.set_flags(ImGuiMultiSelectFlags_SingleSelect);
    co_await click(s.list);
    co_await press(s.list, ImGuiMod_Ctrl | ImGuiKey_A);
    CHECK(s.list.selected() == (Indices{1}));
    co_await press(s.list, ImGuiMod_Shift | ImGuiKey_DownArrow);
    CHECK(s.list.selected() == (Indices{2}));
}

// set_selected() changes the selection without calling the callback; a click then replaces it.
IRONCAST_TEST_CO(Lists, "selectable", "set_selected") {
    auto& s = scene();
    s.list.set_selected(0, true).set_selected(2, true);
    co_await frames(2);
    CHECK(s.list.selected() == (Indices{0, 2}));
    CHECK(s.changes.empty());

    co_await click(s.list);
    CHECK(s.list.selected() == (Indices{1}));
}

// Adds and removes apply on the next dispatch, in call order; the rest keep their selection.
IRONCAST_TEST_CO(Lists, "selectable", "add_and_remove") {
    auto& s = scene();
    s.list.set_selected(2, true);
    s.list.remove_item(0).add_item("Date");
    CHECK_EQ(s.list.count(), size_t{3});

    co_await frames(2);
    REQUIRE_EQ(s.list.count(), size_t{3});
    CHECK_EQ(s.list.label(0), std::string("Banana"));
    CHECK_EQ(s.list.label(2), std::string("Date"));
    CHECK(s.list.selected() == (Indices{1}));
    CHECK_NEAR(s.list.height(), 3.0f * ImGui::GetFontSize(), slack);
}

// Disabled: a click selects nothing; enabled again, it does.
IRONCAST_TEST_CO(Lists, "selectable", "disabled") {
    auto& s = scene();
    s.list.set_enabled(false);
    co_await click(s.list);
    CHECK(s.list.selected().empty());
    CHECK(s.changes.empty());

    s.list.set_enabled(true);
    co_await click(s.list);
    CHECK(s.list.selected() == (Indices{1}));
}
