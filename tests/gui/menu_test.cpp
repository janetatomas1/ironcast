#include <yoga/Yoga.h>

#include <ironcast/menubar.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // A bar as wide as its menus, with a submenu.
    struct Bar : Widget {
        MenuBar bar = {this};
        Menu& file = bar.add_menu("File");
        Menu& recent = file.add_menu("Recent");

        Bar() {
            column().align_items(YGAlignFlexStart);
            bar.width(auto_());
        }
    };
}

// Renaming a menu re-measures the bar.
IRONCAST_TEST_CO(Bar, "menu", "renaming_a_menu_widens_the_bar") {
    auto& s = scene();
    const float before = s.bar.width();
    CHECK(before > 0.0f);
    s.file.set_title("File and more");
    co_await frames(2);
    CHECK(s.bar.width() > before + slack);
}

// A menu is measured with its own style: ItemSpacing.x counts twice per header.
IRONCAST_TEST_CO(Bar, "menu", "menu_style_is_measured") {
    auto& s = scene();
    const float before = s.bar.width();
    const ImVec2 spacing = ImGui::GetStyle().ItemSpacing;
    s.file.set_item_spacing(ImVec2{spacing.x + 10.0f, spacing.y});
    co_await frames(2);
    CHECK_NEAR(s.bar.width() - before, 20.0f, slack);
}

// An entry's change marks its parents dirty, through a submenu up to the bar.
IRONCAST_TEST(Bar, "menu", "renaming_a_submenu_dirties_the_bar") {
    auto& s = scene();
    CHECK(!YGNodeIsDirty(s.bar.layout().node()));
    s.recent.set_title("Recent files");
    CHECK(YGNodeIsDirty(s.bar.layout().node()));
}
