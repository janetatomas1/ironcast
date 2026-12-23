#include <memory>

#include <ironcast/testing/testing.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    // Counts its init(), destroy() and destruction.
    struct Counted : Widget {
        int* inits;
        int* destroys;
        int* frees;

        Counted(int* inits, int* destroys, int* frees) : inits(inits), destroys(destroys), frees(frees) {}
        ~Counted() override {
            ++*frees;
        }

        void init() override {
            ++*inits;
            Widget::init();
        }
        void destroy() override {
            ++*destroys;
            Widget::destroy();
        }
    };

    struct Parent : Widget {};
}

// add() returns the child now; it joins on the next dispatch, laid out, and gets init() as the window has started.
IRONCAST_TEST_CO(Parent, "ownership", "add_joins_on_next_dispatch") {
    auto& s = scene();
    int inits = 0, destroys = 0, frees = 0;
    auto& child = s.add<Counted>(&inits, &destroys, &frees);
    CHECK(child.parent() == nullptr);

    co_await frames(1);
    CHECK(child.parent() == &s);
    CHECK_EQ(s.layout().child_count(), size_t{1});
    CHECK_EQ(inits, 1);
}

// adopt() takes a widget built by the caller.
IRONCAST_TEST_CO(Parent, "ownership", "adopt") {
    auto& s = scene();
    auto& child = s.adopt(std::make_unique<Widget>());
    co_await frames(1);
    CHECK(child.parent() == &s);
    CHECK_EQ(s.layout().child_count(), size_t{1});
}

// remove() destroy()s and frees the child on the next dispatch; the others stay.
IRONCAST_TEST_CO(Parent, "ownership", "remove") {
    auto& s = scene();
    int inits = 0, destroys = 0, frees = 0, otherFrees = 0;
    auto& first = s.add<Counted>(&inits, &destroys, &frees);
    s.add<Counted>(&inits, &destroys, &otherFrees);
    co_await frames(1);

    s.remove(first);
    CHECK_EQ(frees, 0);
    co_await frames(1);
    CHECK_EQ(destroys, 1);
    CHECK_EQ(frees, 1);
    CHECK_EQ(otherFrees, 0);
    CHECK_EQ(s.layout().child_count(), size_t{1});
}

// own(): a parent, but no place in the Yoga tree.
IRONCAST_TEST_CO(Parent, "ownership", "own") {
    auto& s = scene();
    auto& entry = s.own<Widget>();
    co_await frames(1);
    CHECK(entry.parent() == &s);
    CHECK_EQ(s.layout().child_count(), size_t{0});
}

// Owned children die with their parent.
IRONCAST_TEST_CO(Parent, "ownership", "children_die_with_the_parent") {
    int inits = 0, destroys = 0, frees = 0;
    auto holder = std::make_unique<Widget>();
    holder->add<Counted>(&inits, &destroys, &frees);
    co_await frames(1);
    holder.reset();
    CHECK_EQ(frees, 1);
}

// A parent dropped before it took its child frees the child with the queued action.
IRONCAST_TEST_CO(Parent, "ownership", "add_to_a_dead_parent") {
    int inits = 0, destroys = 0, frees = 0;
    auto holder = std::make_unique<Widget>();
    holder->add<Counted>(&inits, &destroys, &frees);
    holder.reset();
    co_await frames(1);
    CHECK_EQ(frees, 1);
}

// A member that outlives its parent is detached, not freed.
IRONCAST_TEST(Parent, "ownership", "member_outliving_its_parent") {
    std::unique_ptr<Widget> member;
    {
        Widget parent;
        member = std::make_unique<Widget>("", &parent);
        CHECK(member->parent() == &parent);
    }
    CHECK(member->parent() == nullptr);
    CHECK(member->layout().parent() == nullptr);
}
