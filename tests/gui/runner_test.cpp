#include <ironcast/ironcast.hpp>
#include <ironcast/testing/testing.hpp>

using namespace ironcast;

namespace {
    // A fixture that sets up nothing: no window, the body runs on the first dispatch.
    struct NoWindow : testing::Test {};
}

IRONCAST_TEST(NoWindow, "runner", "no_window") {
    CHECK_EQ(Ironcast::current().window_count(), size_t{0});
}
