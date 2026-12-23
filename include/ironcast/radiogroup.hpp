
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

        // Options hold a pointer to selected_, so moves re-point them at the new group.
        RadioGroup(RadioGroup&& other) noexcept;
        RadioGroup& operator=(RadioGroup&& other) noexcept;

        // Returned reference stays valid for the RadioGroup's lifetime.
        RadioButton& add_option(const std::string& label);
        RadioButton& add_option(const std::string& label, fu2::unique_function<void()> callback);
        // Removes and destroys the option at index; later options move down by one, so values stay equal to
        // indices. The same option stays selected; if it was the removed one, the first option is. Not from
        // inside a draw.
        void remove_option(size_t index);

        // Index of the selected option. set_selected() doesn't call the option's callback.
        [[nodiscard]] int selected() const;
        void set_selected(int index);

        bool show() override;
    };
}
