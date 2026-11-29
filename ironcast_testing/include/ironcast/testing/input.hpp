#pragma once

#include <ironcast/testing/task.hpp>

namespace ironcast {
    class Widget;
}

namespace ironcast::testing {
    // co_await hover(widget): moves the mouse to the centre of the widget, in its own window.
    Frames hover(Widget& widget);
}
