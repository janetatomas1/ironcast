
#pragma once

#include <string>
#include <function2/function2.hpp>

#include "ironcast/widget.hpp"
#include "ironcast/assert.hpp"
#include "ironcast/radiobutton.hpp"

namespace ironcast {
    // A set of RadioButtons of which exactly one is selected, by index; the first one at the start.
    // Options are its Yoga children, in a column by default; row() lays them out side by side.
    // Options are owned children, added through add_option(), which links them to selected_.
    class RadioGroup : public Widget {
        int selected_ = 0;

        // Sets each option's value to its index, once the queued adds and removes have happened.
        void renumber();
        // Children go through this class's own functions, which keep its state in step.
        using Widget::add;
        using Widget::adopt;
        using Widget::own;
        using Widget::remove;

    public:
        [[nodiscard]] size_t count() const {
            return owned_count();
        }
        RadioButton& at(size_t index) {
            IRONCAST_DEBUG_ASSERT(index < count(), "RadioGroup::at index out of range", index, count());
            return owned<RadioButton>()[index];
        }
        // The options, in the order they were added.
        auto items() {
            return owned<RadioButton>();
        }

        RadioGroup(Widget* parent = nullptr);

        // The option joins the group on the next dispatch (count() doesn't include it until then). The
        // returned reference stays valid until the option is removed or the group is destroyed.
        RadioButton& add_option(const std::string& label);
        RadioButton& add_option(const std::string& label, fu2::unique_function<void()> callback);
        // Removes and destroys the option at index on the next dispatch, the index resolved then; later options
        // move down by one, so values stay equal to indices. The same option stays selected; if it was the
        // removed one, the first option is.
        void remove_option(size_t index);

        // Index of the selected option. set_selected() doesn't call the option's callback.
        [[nodiscard]] int selected() const;
        void set_selected(int index);

        bool show() override;
    };
}
