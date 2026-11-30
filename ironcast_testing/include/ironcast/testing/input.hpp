#pragma once

#include <string_view>

#include <imgui.h>

#include <ironcast/testing/task.hpp>

namespace ironcast {
    class Widget;
}

namespace ironcast::testing {
    // Simulated mouse input, into the ImGui context of the widget's own window, at the centre of what the
    // widget last drew. ImGui applies one input change per frame; each function returns the frames to
    // co_await until all of it has been applied and a Button's (deferred) callback has run.

    // Moves the mouse onto the widget.
    Frames hover(Widget& widget);
    // Moves the mouse out of the widget's window: nothing is hovered.
    Frames move_away(Widget& widget);
    // Moves onto the widget, then presses and releases button.
    Frames click(Widget& widget, ImGuiMouseButton button = ImGuiMouseButton_Left);
    // Two clicks in a row, close enough in time and place for ImGui to count as a double click.
    Frames double_click(Widget& widget, ImGuiMouseButton button = ImGuiMouseButton_Left);
    // Presses on the widget, moves by delta, releases (e.g. a slider, a splitter).
    Frames drag(Widget& widget, ImVec2 delta);
    // Presses on from, moves onto to, releases (e.g. drag and drop). Both in the same window.
    Frames drag(Widget& from, Widget& to);
    // Scrolls the mouse wheel over the widget: dy > 0 scrolls up, dx > 0 left (ImGui's convention).
    Frames scroll(Widget& widget, float dy, float dx = 0.0f);

    // Simulated keyboard input, into the widget's window. It reaches the focused item: click() a text field
    // before typing into it.

    // Types text (UTF-8) as characters.
    Frames type(Widget& widget, std::string_view text);
    // Presses and releases a key, with modifiers held: press(w, ImGuiKey_Enter), press(w, ImGuiMod_Ctrl | ImGuiKey_A).
    Frames press(Widget& widget, ImGuiKeyChord chord);
}
