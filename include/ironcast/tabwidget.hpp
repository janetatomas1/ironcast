#pragma once

#include <memory>
#include <string>

#include "ironcast/assert.hpp"

#include "ironcast/widget.hpp"

namespace ironcast {
    // Pages with a tabbar above them, one tab per page. The strip is the first Yoga
    // child, the pages follow; only the selected page is displayed, the others get
    // display(YGDisplayNone), so Yoga gives them no space.
    // Pages are owned children, added through add_tab().
    class TabWidget : public Widget {
        struct TabBar: Widget {
            ImGuiTabBarFlags flags_ = ImGuiTabBarFlags_None;
            bool stretch_ = true;
            TabWidget *tabWidget;
            size_t selected_ = 0;
            // The tab ImGui showed last frame, to tell its own switches from set_selected(). SIZE_MAX until
            // ImGui shows selected_, so the first page is pushed too.
            size_t shown_ = SIZE_MAX;
            std::string groupID;

            TabBar(TabWidget* parent);
            bool show() override;
            ImVec2 measure(
                float width,
                YGMeasureMode widthMode,
                float height,
                YGMeasureMode heightMode
            ) override;
        };

        TabBar tabBar = TabBar(this);

        // Shows page index and hides the previously selected one.
        void display_page(size_t index);
        // After add(): hides the page unless it is the first, and widens the strip.
        void page_added(Widget& page);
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
            IRONCAST_DEBUG_ASSERT(index < count(), "TabWidget::at index out of range", index, count());
            return owned<Widget>()[index];
        }
        // The pages, in the order they were added.
        auto items() {
            return owned<Widget>();
        }

        TabWidget(Widget* parent = nullptr);

        // Adds a page; its title() is the tab label. The page is built now, but joins the tabs
        // on the next dispatch (count() doesn't include it until then). The returned reference
        // stays valid until the page is removed or the TabWidget is destroyed.
        template <WidgetConcept W = Widget, class... Args>
        W& add_tab(Args&&... args) {
            W& page = Widget::add<W>(std::forward<Args>(args)...);
            page_added(page);
            return page;
        }

        // Same as above for a page built by the caller; takes ownership of it.
        template <WidgetConcept W>
        W& add_tab(std::unique_ptr<W> page) {
            IRONCAST_DEBUG_ASSERT(page != nullptr, "TabWidget::add_tab called with null");
            W& ref = Widget::adopt(std::move(page));
            page_added(ref);
            return ref;
        }

        // Removes and destroys the page at index on the next dispatch. The index is resolved
        // then, so queued adds and removes apply in call order.
        void remove_tab(size_t index);

        [[nodiscard]] size_t selected() const;
        TabWidget& set_selected(size_t index);

        TabWidget& set_flags(ImGuiTabBarFlags flags);
        [[nodiscard]] ImGuiTabBarFlags flags() const;

        // When true (the default), the tabs share the bar's width equally; with too many tabs the
        // share drops below the labels' width and ImGui shortens them with "...". When false, tabs
        // have their natural width.
        TabWidget& set_stretch(bool stretch);
        [[nodiscard]] bool stretch() const;

        bool show() override;
    };
}
