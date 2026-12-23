
#include "ironcast/assert.hpp"

#include "ironcast/radiogroup.hpp"
#include "ironcast/ironcast.hpp"

using namespace ironcast::literals;

namespace ironcast {
    RadioGroup::RadioGroup(Widget* parent)
    : Widget("", parent) {
        column();
        gap(0.5_pcts);
    }

    RadioButton& RadioGroup::add_option(const std::string& label) {
        auto& rb = Widget::add<RadioButton>(label, &selected_, 0);
        rb.margin(10);
        renumber();
        return rb;
    }

    RadioButton& RadioGroup::add_option(const std::string& label, fu2::unique_function<void()> callback) {
        auto& rb = Widget::add<RadioButton>(label, &selected_, 0, std::move(callback));
        rb.margin(10);
        renumber();
        return rb;
    }

    void RadioGroup::renumber() {
        // Posted after the add or remove, so it sees the options as they are then.
        post([](auto& self) {
            int value = 0;
            for (auto& option : self.items()) {
                option.value_ = value++;
            }
        });
    }

    void RadioGroup::remove_option(size_t index) {
        post([index](auto& self) {
            IRONCAST_DEBUG_ASSERT(index < self.count(), "RadioGroup::remove_option index out of range", index, self.count());
            self.remove_now(self.at(index));

            const int removed = static_cast<int>(index);
            if (self.selected_ > removed) {
                self.selected_ -= 1;
            } else if (self.selected_ == removed) {
                self.selected_ = 0;
            }
        });
        renumber();
    }

    int RadioGroup::selected() const {
        return selected_;
    }

    void RadioGroup::set_selected(int index) {
        IRONCAST_DEBUG_ASSERT(index >= 0 && static_cast<size_t>(index) < count(),
                     "RadioGroup::set_selected index out of range", index, count());
        selected_ = index;
    }

    bool RadioGroup::show() {
        int before = selected_;
        Widget::show();
        return selected_ != before;
    }
}
