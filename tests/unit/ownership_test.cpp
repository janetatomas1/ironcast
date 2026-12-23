// Widget ownership: add/adopt/own children are owned by their parent; members passed a parent are only laid out.

#include <memory>

#include <gtest/gtest.h>

#include <ironcast/widget.hpp>

using namespace ironcast;

namespace {
    struct Counted : Widget {
        int* destroyed;
        int* freed;

        Counted(int* destroyed, int* freed, Widget* parent = nullptr) : Widget("", parent), destroyed(destroyed), freed(freed) {}
        ~Counted() override {
            ++*freed;
        }

        void destroy() override {
            ++*destroyed;
            Widget::destroy();
        }
    };
}

TEST(Ownership, AddedChildIsLaidOutAndDiesWithItsParent) {
    int destroyed = 0;
    int freed = 0;
    {
        Widget parent;
        auto& child = parent.add<Counted>(&destroyed, &freed);
        EXPECT_EQ(child.parent(), &parent);
        EXPECT_EQ(parent.layout().child_count(), 1u);
    }
    EXPECT_EQ(freed, 1);
}

TEST(Ownership, AdoptTakesABuiltWidget) {
    Widget parent;
    auto& child = parent.adopt(std::make_unique<Widget>());
    EXPECT_EQ(child.parent(), &parent);
    EXPECT_EQ(parent.layout().child_count(), 1u);
}

TEST(Ownership, RemoveDestroysAndFreesTheChild) {
    int destroyed = 0;
    int freed = 0;
    int otherFreed = 0;
    Widget parent;
    auto& first = parent.add<Counted>(&destroyed, &freed);
    parent.add<Counted>(&destroyed, &otherFreed);

    parent.remove(first);
    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(freed, 1);
    EXPECT_EQ(otherFreed, 0);
    EXPECT_EQ(parent.layout().child_count(), 1u);
}

TEST(Ownership, OwnedChildHasAParentButIsNotLaidOut) {
    Widget parent;
    auto& entry = parent.own<Widget>();
    EXPECT_EQ(entry.parent(), &parent);
    EXPECT_EQ(parent.layout().child_count(), 0u);
}

TEST(Ownership, MemberOutlivingItsParentIsDetached) {
    // Declared before its parent, so destroyed after it.
    std::unique_ptr<Widget> member;
    {
        Widget parent;
        member = std::make_unique<Widget>("", &parent);
        EXPECT_EQ(member->parent(), &parent);
    }
    EXPECT_EQ(member->parent(), nullptr);
    EXPECT_EQ(member->layout().parent(), nullptr);
}

TEST(Ownership, MovedParentKeepsItsChildren) {
    Widget parent;
    auto& owned = parent.add<Widget>();
    Widget member("", &parent);

    Widget moved(std::move(parent));
    EXPECT_EQ(owned.parent(), &moved);
    EXPECT_EQ(member.parent(), &moved);
    EXPECT_EQ(moved.layout().child_count(), 2u);
}
