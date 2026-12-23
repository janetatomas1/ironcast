#include <string>
#include <vector>

#include <ironcast/radiobutton.hpp>
#include <ironcast/radiogroup.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // A group whose options record which callback ran, and two standalone buttons sharing an int.
    struct Radios : Widget {
        std::vector<std::string> picks;
        RadioGroup group = {this};
        int shared = 0;
        RadioButton yes = {"Yes", &shared, 0, this};
        RadioButton no = {"Yes##no", &shared, 1, this};
        RadioButton bare = {"##bare", &shared, 2, this};

        Radios() {
            // Not stretched across the column: each option keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
            group.align_items(YGAlignFlexStart);
            for (const char* name : {"Small", "Medium", "Large"}) {
                group.add_option(name, [this, name] { picks.emplace_back(name); });
            }
        }
    };
}

// Unsized: a circle plus the label, drawn at that size. No label, just the circle. Text after "##" doesn't count.
IRONCAST_TEST(Radios, "radio", "natural_size") {
    const auto& s = scene();
    for (const RadioButton* radio : {&s.yes, &s.no, &s.bare}) {
        CHECK(radio->width() > 0);
        CHECK_NEAR(radio->drawn_max().x - radio->drawn_min().x, radio->width(), slack);
        CHECK_NEAR(radio->drawn_max().y - radio->drawn_min().y, radio->height(), slack);
    }
    CHECK(s.yes.width() > s.yes.height());
    CHECK_NEAR(s.bare.width(), s.bare.height(), slack);
    CHECK_NEAR(s.no.width(), s.yes.width(), slack);
}

// The first option is selected at the start, and only it.
IRONCAST_TEST(Radios, "radio", "first_selected_by_default") {
    auto& s = scene();
    CHECK_EQ(s.group.count(), size_t{3});
    CHECK_EQ(s.group.selected(), 0);
    CHECK(s.group.at(0).selected());
    CHECK(!s.group.at(1).selected());
    CHECK(!s.group.at(2).selected());
    CHECK(s.picks.empty());
}

// A click moves the selection there, and only that option's callback runs.
IRONCAST_TEST_CO(Radios, "radio", "click_selects") {
    auto& s = scene();
    co_await click(s.group.at(2));
    CHECK_EQ(s.group.selected(), 2);
    CHECK(s.group.at(2).selected());
    CHECK(!s.group.at(0).selected());

    co_await click(s.group.at(1));
    CHECK_EQ(s.group.selected(), 1);
    CHECK(s.picks == (std::vector<std::string>{"Large", "Medium"}));
}

// Clicking the selected option keeps it, without calling its callback.
IRONCAST_TEST_CO(Radios, "radio", "click_selected_no_callback") {
    auto& s = scene();
    co_await click(s.group.at(0));
    CHECK_EQ(s.group.selected(), 0);
    CHECK(s.picks.empty());
}

// set_selected() and select() change the selection without calling the callback.
IRONCAST_TEST_CO(Radios, "radio", "set_selected") {
    auto& s = scene();
    s.group.set_selected(2);
    co_await frames(2);
    CHECK(s.group.at(2).selected());

    s.group.at(1).select();
    co_await frames(2);
    CHECK_EQ(s.group.selected(), 1);
    CHECK(s.picks.empty());
}

// Removing an option renumbers the rest and keeps the same one selected; removing the selected one selects
// the first. Clicks still go to the right option afterwards.
IRONCAST_TEST_CO(Radios, "radio", "remove_option") {
    auto& s = scene();
    s.group.set_selected(2);
    s.group.remove_option(0);
    co_await frames(1);
    CHECK_EQ(s.group.count(), size_t{2});
    CHECK_EQ(s.group.selected(), 1);
    CHECK(s.group.at(1).selected());

    s.group.remove_option(1);
    co_await frames(1);
    CHECK_EQ(s.group.selected(), 0);
    co_await frames(2);

    s.group.add_option("Huge", [&s] { s.picks.emplace_back("Huge"); });
    co_await frames(2);
    co_await click(s.group.at(1));
    CHECK_EQ(s.group.selected(), 1);
    CHECK(s.picks == (std::vector<std::string>{"Huge"}));
}

// A column by default; row() puts the options side by side.
IRONCAST_TEST_CO(Radios, "radio", "row") {
    auto& s = scene();
    CHECK(s.group.at(1).drawn_min().y > s.group.at(0).drawn_max().y);
    s.group.row();
    co_await frames(2);
    CHECK_NEAR(s.group.at(1).drawn_min().y, s.group.at(0).drawn_min().y, slack);
    CHECK(s.group.at(1).drawn_min().x > s.group.at(0).drawn_max().x);
}

// Standalone buttons share the int they point at.
IRONCAST_TEST_CO(Radios, "radio", "standalone") {
    auto& s = scene();
    CHECK(s.yes.selected());
    co_await click(s.no);
    CHECK_EQ(s.shared, 1);
    CHECK(s.no.selected());
    CHECK(!s.yes.selected());
}

// Disabled: a click doesn't select it; enabled again, it does.
IRONCAST_TEST_CO(Radios, "radio", "disabled") {
    auto& s = scene();
    s.group.at(1).set_enabled(false);
    co_await click(s.group.at(1));
    CHECK_EQ(s.group.selected(), 0);

    s.group.at(1).set_enabled(true);
    co_await click(s.group.at(1));
    CHECK_EQ(s.group.selected(), 1);
}
