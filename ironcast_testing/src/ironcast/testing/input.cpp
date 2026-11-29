#include "ironcast/testing/input.hpp"

#include <imgui.h>

#include "ironcast/gpubackend.hpp"
#include "ironcast/widget.hpp"
#include "ironcast/window.hpp"

namespace ironcast::testing {
    Frames hover(Widget& widget) {
        // The event goes to the ImGui context of the widget's window.
        widget.window()->backend()->make_current();

        const ImVec2 min = widget.drawn_min();
        const ImVec2 max = widget.drawn_max();
        ImGui::GetIO().AddMousePosEvent((min.x + max.x) / 2, (min.y + max.y) / 2);
        return {1};
    }

    Frames click(Widget& widget) {
        hover(widget);
        // ImGui applies one change per frame: move, press, release. Then one more dispatch, because a
        // Button runs its callback from an action after the frame it was clicked in.
        ImGuiIO& io = ImGui::GetIO();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        return {4};
    }
}
