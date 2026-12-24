// Widget::on_create/on_free/on_init/on_destroy: emitted for every widget.

#include <vector>

#include <gtest/gtest.h>

#include <ironcast/widget.hpp>

using namespace ironcast;

namespace {
    class Hooks : public ::testing::Test {
    protected:
        std::vector<const Widget*> created;
        std::vector<const Widget*> freed;
        std::vector<const Widget*> initialized;
        std::vector<const Widget*> destroyed;

        // Scoped: disconnected when the test ends.
        Connection onCreate = Widget::on_create().connect([this](Widget& w) { created.push_back(&w); });
        Connection onFree = Widget::on_free().connect([this](Widget& w) { freed.push_back(&w); });
        Connection onInit = Widget::on_init().connect([this](Widget& w) { initialized.push_back(&w); });
        Connection onDestroy = Widget::on_destroy().connect([this](Widget& w) { destroyed.push_back(&w); });
    };
}

TEST_F(Hooks, CreatedAndFreed) {
    const Widget* address = nullptr;
    {
        Widget widget;
        address = &widget;
        ASSERT_EQ(created.size(), 1u);
        EXPECT_EQ(created[0], address);
        EXPECT_TRUE(freed.empty());
    }
    ASSERT_EQ(freed.size(), 1u);
    EXPECT_EQ(freed[0], address);
}

// init() reports the children first, destroy() the parent first.
TEST_F(Hooks, InitializedAndDestroyed) {
    Widget parent;
    Widget child("", &parent);

    parent.init();
    ASSERT_EQ(initialized.size(), 2u);
    EXPECT_EQ(initialized[0], &child);
    EXPECT_EQ(initialized[1], &parent);

    parent.destroy();
    ASSERT_EQ(destroyed.size(), 2u);
    EXPECT_EQ(destroyed[0], &parent);
    EXPECT_EQ(destroyed[1], &child);
}

TEST_F(Hooks, DisconnectedSlotsAreNotCalled) {
    onCreate.disconnect();
    onInit.disconnect();
    onDestroy.disconnect();
    Widget widget;
    widget.init();
    widget.destroy();
    EXPECT_TRUE(created.empty());
    EXPECT_TRUE(initialized.empty());
    EXPECT_TRUE(destroyed.empty());
}
