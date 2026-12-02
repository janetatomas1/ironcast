#include "ironcast/testing/input.hpp"

#include <cfloat>
#include <string>

#include <function2/function2.hpp>

#include "ironcast/gpubackend.hpp"
#include "ironcast/ironcast.hpp"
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

        // Gives the widget's window more input delay dispatches from now, for the frame after that dispatch.
        // ImGui applies mouse moves together with the next button change in one frame, so input that must
        // be seen frame by frame (a held drag) is spread out this way.
        void later(Widget& widget, uint64_t delay, fu2::unique_function<void(ImGuiIO&)> events) {
            Ironcast::current().add_action([&widget, events = std::move(events)]() mutable {
                events(input(widget));
            }, delay);
        }

        // Test frames are fast (no vsync), so a press soon after the last one at the same spot would count as
        // a double click (a drag field turns into a text box): forget the last click, so this one is single.
        void forget_last_click(ImGuiIO& io, ImGuiMouseButton button) {
            io.MouseClickedTime[button] = -DBL_MAX;
        }

        // Presses at from, moves halfway, then to to, and releases, each in its own frame: a slider follows
        // the held mouse, and drag and drop accepts while held over the target. 4 frames + 1 for callbacks.
        Frames drag_between(Widget& widget, ImVec2 from, ImVec2 to) {
            ImGuiIO& io = input(widget);
            forget_last_click(io, ImGuiMouseButton_Left);
            io.AddMousePosEvent(from.x, from.y);
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
            later(widget, 1, [mid = ImVec2{(from.x + to.x) / 2, (from.y + to.y) / 2}](ImGuiIO& io) {
                io.AddMousePosEvent(mid.x, mid.y);
            });
            later(widget, 2, [to](ImGuiIO& io) {
                io.AddMousePosEvent(to.x, to.y);
            });
            later(widget, 3, [](ImGuiIO& io) {
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
            });
            return {5};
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
        forget_last_click(io, button);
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
