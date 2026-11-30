#include "ironcast/testing/input.hpp"

#include <cfloat>
#include <string>

#include "ironcast/gpubackend.hpp"
#include "ironcast/widget.hpp"
#include "ironcast/window.hpp"

namespace ironcast::testing {
    namespace {
        // The ImGui input of the widget's window, with that window's context made current.
        ImGuiIO& input(Widget& widget) {
            widget.window()->backend()->make_current();
            return ImGui::GetIO();
        }

        ImVec2 centre(const Widget& widget) {
            const ImVec2 min = widget.drawn_min();
            const ImVec2 max = widget.drawn_max();
            return {(min.x + max.x) / 2, (min.y + max.y) / 2};
        }

        // Presses at from, moves halfway, then to to, and releases: the extra move keeps the button held
        // for a frame over the target (drag and drop accepts while held). 5 changes + 1 for callbacks.
        Frames drag_between(Widget& widget, ImVec2 from, ImVec2 to) {
            ImGuiIO& io = input(widget);
            io.AddMousePosEvent(from.x, from.y);
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
            io.AddMousePosEvent((from.x + to.x) / 2, (from.y + to.y) / 2);
            io.AddMousePosEvent(to.x, to.y);
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
            return {6};
        }
    }

    Frames hover(Widget& widget) {
        const ImVec2 position = centre(widget);
        input(widget).AddMousePosEvent(position.x, position.y);
        return {1};
    }

    Frames move_away(Widget& widget) {
        // ImGui's "no mouse" position.
        input(widget).AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        return {1};
    }

    Frames click(Widget& widget, ImGuiMouseButton button) {
        hover(widget);
        // Move, press, release: one per frame. Then one more dispatch, because a Button runs its callback
        // from an action after the frame it was clicked in.
        ImGuiIO& io = ImGui::GetIO();
        io.AddMouseButtonEvent(button, true);
        io.AddMouseButtonEvent(button, false);
        return {4};
    }

    Frames double_click(Widget& widget, ImGuiMouseButton button) {
        hover(widget);
        // Within io.MouseDoubleClickTime as long as frames are fast (no vsync in tests).
        ImGuiIO& io = ImGui::GetIO();
        io.AddMouseButtonEvent(button, true);
        io.AddMouseButtonEvent(button, false);
        io.AddMouseButtonEvent(button, true);
        io.AddMouseButtonEvent(button, false);
        return {6};
    }

    Frames drag(Widget& widget, ImVec2 delta) {
        const ImVec2 from = centre(widget);
        return drag_between(widget, from, {from.x + delta.x, from.y + delta.y});
    }

    Frames drag(Widget& from, Widget& to) {
        return drag_between(from, centre(from), centre(to));
    }

    Frames scroll(Widget& widget, float dy, float dx) {
        hover(widget);
        // Move, wheel; the scroll is applied when the window is laid out the frame after.
        ImGui::GetIO().AddMouseWheelEvent(dx, dy);
        return {3};
    }

    Frames type(Widget& widget, std::string_view text) {
        // All characters land in one frame; then one more for callbacks.
        input(widget).AddInputCharactersUTF8(std::string(text).c_str());
        return {2};
    }

    Frames press(Widget& widget, ImGuiKeyChord chord) {
        ImGuiIO& io = input(widget);
        const auto key = static_cast<ImGuiKey>(chord & ~ImGuiMod_Mask_);
        const ImGuiKey mods[] = {ImGuiMod_Ctrl, ImGuiMod_Shift, ImGuiMod_Alt, ImGuiMod_Super};

        // Down in one frame (modifiers first), up in the next; then one more for callbacks.
        for (const ImGuiKey mod : mods) {
            if (chord & mod) {
                io.AddKeyEvent(mod, true);
            }
        }
        io.AddKeyEvent(key, true);
        io.AddKeyEvent(key, false);
        for (const ImGuiKey mod : mods) {
            if (chord & mod) {
                io.AddKeyEvent(mod, false);
            }
        }
        return {3};
    }
}
