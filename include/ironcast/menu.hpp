
#pragma once

#include <string>

#include <function2/function2.hpp>

#include "ironcast/assert.hpp"
#include "ironcast/widget.hpp"

namespace ironcast {
    // Entries of a Menu are drawn in ImGui's popup flow, not placed by Yoga:
    // they are owned by the Menu and never added to the Yoga tree.

    // A clickable entry of a Menu, with an optional shortcut text and check mark.
    class MenuItem : public Widget {
        std::string shortcut_;
        fu2::unique_function<void()> callback_;
        bool checkable_ = false;
        bool checked_ = false;

    public:
        MenuItem(
            const std::string& title,
            fu2::unique_function<void()> callback = nullptr,
            const std::string& shortcut = ""
        );

        // The shortcut is only displayed; ImGui does not bind it.
        MenuItem& set_shortcut(const std::string& shortcut);
        [[nodiscard]] const std::string& shortcut() const;

        // Called on the next dispatch after a click (see post()). Empty = none.
        MenuItem& set_callback(fu2::unique_function<void()> callback);
        // Empty when none is set.
        [[nodiscard]] const fu2::unique_function<void()>& callback() const;

        // A checkable item toggles checked() when clicked, before the callback runs.
        MenuItem& set_checkable(bool checkable);
        [[nodiscard]] bool checkable() const;
        MenuItem& set_checked(bool checked);
        [[nodiscard]] bool checked() const;

        bool show() final;
    };

    // A horizontal line between entries of a Menu; added with Menu::add_separator().
    class MenuSeparator : public Widget {
    public:
        bool show() final;
    };

    // A menu header in a MenuBar, or a submenu in another Menu, opening a list of entries.
    // Entries are owned children drawn outside Yoga (Widget::own()), added through add_item(), add_menu() and
    // add_separator().
    class Menu : public Widget {
        // Children go through this class's own functions, which keep its state in step.
        using Widget::add;
        using Widget::adopt;
        using Widget::own;
        using Widget::remove;

    public:
        [[nodiscard]] size_t count() const {
            return owned_count();
        }
        Widget& at(size_t index) {
            IRONCAST_DEBUG_ASSERT(index < count(), "Menu::at index out of range", index, count());
            return owned<Widget>()[index];
        }
        // The entries, in the order they were added.
        auto items() {
            return owned<Widget>();
        }

        Menu(const std::string& title);

        // Returned references stay valid for the Menu's lifetime.
        MenuItem& add_item(
            const std::string& title,
            fu2::unique_function<void()> callback = nullptr,
            const std::string& shortcut = ""
        );
        Menu& add_menu(const std::string& title);
        Menu& add_separator();

        // Draws the menu header and, while open, its entries. Must be called inside a
        // menu bar or another open menu.
        bool show() override;
    };
}
