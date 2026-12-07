#include <string>
#include <vector>

#include <ironcast/dropdown.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // A dropdown that records every index its callback gets, and unsized ones for the natural size.
    struct Dropdowns : Widget {
        std::vector<int> changes;
        Dropdown fruit = {"Fruit", this};
        Dropdown plain = {"OK", this};
        Dropdown hidden = {"OK##hidden", this};
        Dropdown bare = {"##bare", this};
        Dropdown fitted = {"##fitted", this};

        Dropdowns() {
            // Not stretched across the column: each dropdown keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
            fruit.add_option("Apple").add_option("Banana").add_option("Cherry");
            fruit.set_callback([this](int index) { changes.push_back(index); });
            fitted.add_option("A").add_option("A much longer option");
            fitted.set_flags(ImGuiComboFlags_WidthFitPreview);
        }
    };
}

// The options aren't widgets, so they are picked with the keyboard: a click opens the popup with the first option
// (or the selected one) focused, Down moves the focus, Enter picks.
#define PICK(dropdown, downs)                                   \
    co_await click(dropdown);                                   \
    for (int down = 0; down < (downs); ++down) {                \
        co_await press(dropdown, ImGuiKey_DownArrow);           \
    }                                                           \
    co_await press(dropdown, ImGuiKey_Enter)

// Unsized: a default-width field plus the label, one frame high, drawn at that size. Text after "##" doesn't
// count; no label, a narrower dropdown.
IRONCAST_TEST(Dropdowns, "dropdown", "natural_size") {
    const auto& s = scene();
    for (const Dropdown* dropdown : {&s.plain, &s.hidden, &s.bare}) {
        CHECK(dropdown->width() > 0);
        CHECK_NEAR(dropdown->height(), s.plain.height(), slack);
        CHECK_NEAR(dropdown->drawn_max().x - dropdown->drawn_min().x, dropdown->width(), slack);
        CHECK_NEAR(dropdown->drawn_max().y - dropdown->drawn_min().y, dropdown->height(), slack);
    }
    CHECK_NEAR(s.hidden.width(), s.plain.width(), slack);
    CHECK(s.bare.width() < s.plain.width());
}

IRONCAST_TEST(Dropdowns, "dropdown", "nothing_selected_by_default") {
    const auto& s = scene();
    CHECK_EQ(s.fruit.selected(), -1);
    CHECK(!s.fruit.has_selection());
    CHECK_EQ(s.fruit.count(), size_t{3});
    CHECK_EQ(s.fruit.placeholder(), std::string("Select..."));
}

// Picking an option selects it, and the callback gets its index.
IRONCAST_TEST_CO(Dropdowns, "dropdown", "pick") {
    auto& s = scene();
    PICK(s.fruit, 1);
    CHECK_EQ(s.fruit.selected(), 1);
    CHECK_EQ(s.fruit.selected_label(), std::string("Banana"));
    REQUIRE_EQ(s.changes.size(), size_t{1});
    CHECK_EQ(s.changes[0], 1);
}

// Reopened, the focus starts on the selected option; picking it again doesn't call the callback.
IRONCAST_TEST_CO(Dropdowns, "dropdown", "same_option_no_callback") {
    auto& s = scene();
    PICK(s.fruit, 2);
    REQUIRE_EQ(s.fruit.selected(), 2);
    PICK(s.fruit, 0);
    CHECK_EQ(s.fruit.selected(), 2);
    CHECK_EQ(s.changes.size(), size_t{1});
}

// Escape closes the popup without picking: a later Enter picks nothing.
IRONCAST_TEST_CO(Dropdowns, "dropdown", "escape_closes") {
    auto& s = scene();
    co_await click(s.fruit);
    co_await press(s.fruit, ImGuiKey_DownArrow);
    co_await press(s.fruit, ImGuiKey_Escape);
    co_await press(s.fruit, ImGuiKey_Enter);
    CHECK_EQ(s.fruit.selected(), -1);
    CHECK(s.changes.empty());
}

// set_selected() changes the selection without calling the callback.
IRONCAST_TEST_CO(Dropdowns, "dropdown", "set_selected") {
    auto& s = scene();
    s.fruit.set_selected(2);
    co_await frames(2);
    CHECK_EQ(s.fruit.selected_label(), std::string("Cherry"));
    CHECK(s.changes.empty());

    s.fruit.set_selected(-1);
    CHECK(!s.fruit.has_selection());
}

// Inserting before the selection shifts it; removing the selected option clears it.
IRONCAST_TEST(Dropdowns, "dropdown", "insert_and_remove") {
    auto& s = scene();
    s.fruit.set_selected(1);
    s.fruit.insert_option(0, "Apricot");
    CHECK_EQ(s.fruit.selected(), 2);
    CHECK_EQ(s.fruit.selected_label(), std::string("Banana"));

    s.fruit.remove_option(0);
    CHECK_EQ(s.fruit.selected(), 1);
    s.fruit.remove_option(1);
    CHECK_EQ(s.fruit.selected(), -1);
    CHECK_EQ(s.fruit.count(), size_t{2});

    s.fruit.clear_options();
    CHECK_EQ(s.fruit.count(), size_t{0});
}

// Disabled: a click doesn't open it, so nothing is picked; enabled again, it is.
IRONCAST_TEST_CO(Dropdowns, "dropdown", "disabled") {
    auto& s = scene();
    s.fruit.set_enabled(false);
    PICK(s.fruit, 1);
    CHECK_EQ(s.fruit.selected(), -1);
    CHECK(s.changes.empty());
    // The keys didn't reach it, but may have reached the next field and opened that one: close it.
    co_await press(s.fruit, ImGuiKey_Escape);

    s.fruit.set_enabled(true);
    PICK(s.fruit, 1);
    CHECK_EQ(s.fruit.selected(), 1);
}

// WidthFitPreview: the width follows the selected label.
IRONCAST_TEST_CO(Dropdowns, "dropdown", "width_fit_preview") {
    auto& s = scene();
    s.fitted.set_selected(0);
    co_await frames(2);
    const float narrow = s.fitted.width();
    s.fitted.set_selected(1);
    co_await frames(2);
    CHECK(s.fitted.width() > narrow);
    CHECK_NEAR(s.fitted.drawn_max().x - s.fitted.drawn_min().x, s.fitted.width(), slack);
}
