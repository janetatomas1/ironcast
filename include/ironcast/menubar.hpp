
#pragma once

#include "ironcast/menu.hpp"

namespace ironcast {
    // A horizontal bar of menus. Yoga places and sizes the bar (full parent width by
    // default, frame height); the menus themselves are drawn in ImGui's menu bar flow.
    // Menus are owned children drawn outside Yoga (Widget::own()), added through add_menu().
    class MenuBar : public Widget {
        // Children go through this class's own functions, which keep its state in step.
        using Widget::add;
        using Widget::adopt;
        using Widget::own;
        using Widget::remove;

    public:
        [[nodiscard]] size_t count() const {
            return owned_count();
        }
        Menu& at(size_t index) {
            IRONCAST_DEBUG_ASSERT(index < count(), "MenuBar::at index out of range", index, count());
            return owned<Menu>()[index];
        }
        // The menus, in the order they were added.
        auto items() {
            return owned<Menu>();
        }

        MenuBar(Widget* parent = nullptr);

        // Returned reference stays valid for the MenuBar's lifetime.
        Menu& add_menu(const std::string& title);

        bool show() override;
        ImVec2 measure(float width, YGMeasureMode widthMode, float height, YGMeasureMode heightMode) override;
    };
}
