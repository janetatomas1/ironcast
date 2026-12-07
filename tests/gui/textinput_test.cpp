#include <string>
#include <vector>

#include <ironcast/textinput.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    constexpr float slack = 1.0f;

    // A field that records every value its callback gets, unsized ones for the natural size, and a multiline one.
    struct TextInputs : Widget {
        std::vector<std::string> changes;
        TextInput field = {"Name", this};
        TextInput plain = {"OK", this};
        TextInput hidden = {"OK##hidden", this};
        TextInput bare = {"##bare", this};
        TextInput hinted = {"OK##hinted", this};
        TextInput editor = {"Notes", this};

        TextInputs() {
            // Not stretched across the column: each field keeps its measured width.
            column(10).align_items(YGAlignFlexStart);
            field.width(300);
            field.set_callback([this](const std::string& value) { changes.push_back(value); });
            hinted.set_hint("type here");
            editor.set_multiline(true);
            editor.width(300).height(120);
        }
    };
}

// Unsized: a default-width field plus the label, one frame high, drawn at that size. Text after "##" doesn't
// count; no label, a narrower field; a hint doesn't change the size.
IRONCAST_TEST(TextInputs, "textinput", "natural_size") {
    const auto& s = scene();
    for (const TextInput* input : {&s.plain, &s.hidden, &s.bare, &s.hinted}) {
        CHECK(input->width() > 0);
        CHECK_NEAR(input->height(), s.plain.height(), slack);
        CHECK_NEAR(input->drawn_max().x - input->drawn_min().x, input->width(), slack);
        CHECK_NEAR(input->drawn_max().y - input->drawn_min().y, input->height(), slack);
    }
    CHECK_NEAR(s.hidden.width(), s.plain.width(), slack);
    CHECK_NEAR(s.hinted.width(), s.plain.width(), slack);
    CHECK(s.bare.width() < s.plain.width());
}

IRONCAST_TEST(TextInputs, "textinput", "empty_by_default") {
    CHECK(scene().field.value().empty());
    CHECK(scene().changes.empty());
}

// Clicked, it takes the typed text; the callback gets the new value.
IRONCAST_TEST_CO(TextInputs, "textinput", "type") {
    auto& s = scene();
    co_await click(s.field);
    co_await type(s.field, "héllo");
    CHECK_EQ(s.field.value(), std::string("héllo"));
    REQUIRE(!s.changes.empty());
    CHECK_EQ(s.changes.back(), std::string("héllo"));
}

// Typing without focus goes nowhere.
IRONCAST_TEST_CO(TextInputs, "textinput", "unfocused_ignores_typing") {
    auto& s = scene();
    co_await type(s.field, "hello");
    CHECK(s.field.value().empty());
    CHECK(s.changes.empty());
}

IRONCAST_TEST_CO(TextInputs, "textinput", "backspace") {
    auto& s = scene();
    co_await click(s.field);
    co_await type(s.field, "abc");
    co_await press(s.field, ImGuiKey_Backspace);
    CHECK_EQ(s.field.value(), std::string("ab"));
    REQUIRE(!s.changes.empty());
    CHECK_EQ(s.changes.back(), std::string("ab"));
}

// Ctrl+A selects all; typing replaces it.
IRONCAST_TEST_CO(TextInputs, "textinput", "select_all_replaces") {
    auto& s = scene();
    s.field.set_value("old text");
    co_await click(s.field);
    co_await press(s.field, ImGuiMod_Ctrl | ImGuiKey_A);
    co_await type(s.field, "new");
    CHECK_EQ(s.field.value(), std::string("new"));
}

// set_value() changes the value without calling the callback, and it is kept across frames.
IRONCAST_TEST_CO(TextInputs, "textinput", "set_value") {
    auto& s = scene();
    s.field.set_value("preset");
    co_await frames(2);
    CHECK_EQ(s.field.value(), std::string("preset"));
    CHECK(s.changes.empty());
}

// With EnterReturnsTrue, the callback runs on Enter, not on every edit.
IRONCAST_TEST_CO(TextInputs, "textinput", "enter_returns_true") {
    auto& s = scene();
    s.field.set_flags(ImGuiInputTextFlags_EnterReturnsTrue);
    co_await click(s.field);
    co_await type(s.field, "hello");
    CHECK(s.changes.empty());

    co_await press(s.field, ImGuiKey_Enter);
    REQUIRE_EQ(s.changes.size(), size_t{1});
    CHECK_EQ(s.changes[0], std::string("hello"));
    CHECK_EQ(s.field.value(), std::string("hello"));
}

// Disabled: it can't be focused, so typing changes nothing; enabled again, it can.
IRONCAST_TEST_CO(TextInputs, "textinput", "disabled") {
    auto& s = scene();
    s.field.set_enabled(false);
    co_await click(s.field);
    co_await type(s.field, "hello");
    CHECK(s.field.value().empty());
    CHECK(s.changes.empty());

    s.field.set_enabled(true);
    co_await click(s.field);
    co_await type(s.field, "hello");
    CHECK_EQ(s.field.value(), std::string("hello"));
}

// Multiline: drawn at its box, and Enter inserts a newline.
IRONCAST_TEST_CO(TextInputs, "textinput", "multiline") {
    auto& s = scene();
    CHECK_NEAR(s.editor.drawn_max().x - s.editor.drawn_min().x, 300.0f, slack);
    CHECK_NEAR(s.editor.drawn_max().y - s.editor.drawn_min().y, 120.0f, slack);

    co_await click(s.editor);
    co_await type(s.editor, "a");
    co_await press(s.editor, ImGuiKey_Enter);
    co_await type(s.editor, "b");
    CHECK_EQ(s.editor.value(), std::string("a\nb"));
}
