#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <ironcast/gpubackend.hpp>
#include <ironcast/image.hpp>
#include <ironcast/ironcast.hpp>
#include <ironcast/testing/input.hpp>
#include <ironcast/testing/testing.hpp>
#include <ironcast/window.hpp>

using namespace ironcast;
using namespace ironcast::testing;

namespace {
    // The test's window with an empty scene, plus a second window, so closing the test's window doesn't end the
    // app (it exits once no window is left) before the checks after it have run.
    struct TwoWindows : SceneTest<Widget> {
        uint64_t otherId = 0;

        void setup(Ironcast& app) override {
            WindowConfig other = config();
            other.title = "other";
            other.width = 320;
            other.height = 240;
            auto window = std::make_unique<Window>(app.make_backend(other));
            otherId = window->id();
            app.add_window(std::move(window));
            SceneTest::setup(app);
        }

        [[nodiscard]] Window& window() const {
            return *Ironcast::current().get_window(window_id());
        }

        [[nodiscard]] Window& other() const {
            return *Ironcast::current().get_window(otherId);
        }
    };

    // Queues an SDL window event (close request, focus, ...) for window, as the OS would.
    void push_window_event(Window& window, SDL_EventType type) {
        SDL_Event event{};
        event.type = type;
        event.window.windowID = SDL_GetWindowID(window.backend()->handle());
        SDL_PushEvent(&event);
    }

    // Queues a key press or release for window.
    void push_key(Window& window, SDL_Keycode key, SDL_Scancode scancode, bool down) {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.windowID = SDL_GetWindowID(window.backend()->handle());
        event.key.key = key;
        event.key.scancode = scancode;
        event.key.down = down;
        SDL_PushEvent(&event);
    }

    // Whether window's ImGui context sees key held down.
    bool key_down(Window& window, ImGuiKey key) {
        window.backend()->make_current();
        return ImGui::IsKeyDown(key);
    }

    // Records the type of every event a window's on_event() gets.
    struct Recorder {
        std::vector<uint32_t> types;
        Connection connection;

        explicit Recorder(Window& window)
        : connection(window.on_event().connect([this](Event& event) { types.push_back(event.sdl.type); })) {}

        [[nodiscard]] bool saw(uint32_t type) const {
            return std::ranges::find(types, type) != types.end();
        }
    };
}

// on_event() gets the events of its own window, not the other window's.
IRONCAST_TEST_CO(TwoWindows, "window", "on_event_own_window") {
    Recorder mine(window());
    Recorder theirs(other());
    push_window_event(window(), SDL_EVENT_WINDOW_FOCUS_GAINED);
    co_await frames(2);
    CHECK(mine.saw(SDL_EVENT_WINDOW_FOCUS_GAINED));
    CHECK(!theirs.saw(SDL_EVENT_WINDOW_FOCUS_GAINED));
}

// An event that belongs to no window reaches every window.
IRONCAST_TEST_CO(TwoWindows, "window", "windowless_event_reaches_all") {
    const uint32_t type = SDL_RegisterEvents(1);
    REQUIRE(type != 0);
    Recorder mine(window());
    Recorder theirs(other());
    SDL_Event event{};
    event.type = type;
    SDL_PushEvent(&event);
    co_await frames(2);
    CHECK(mine.saw(type));
    CHECK(theirs.saw(type));
}

// A close request closes the window: on_window_remove() runs and get_window() is null afterwards.
IRONCAST_TEST_CO(TwoWindows, "window", "close_request_closes") {
    const uint64_t id = window_id();
    std::vector<uint64_t> removed;
    Connection connection = Ironcast::current().on_window_remove().connect([&removed](Window& window) {
        removed.push_back(window.id());
    });
    push_window_event(window(), SDL_EVENT_WINDOW_CLOSE_REQUESTED);
    co_await frames(3);
    CHECK(Ironcast::current().get_window(id) == nullptr);
    CHECK(removed == (std::vector<uint64_t>{id}));
    CHECK_EQ(Ironcast::current().window_count(), size_t{1});
}

// A slot that handles the close request keeps the window open.
IRONCAST_TEST_CO(TwoWindows, "window", "handled_close_request_stays_open") {
    Connection connection = window().on_event().connect([](Event& event) {
        if (event.sdl.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            event.handled = true;
        }
    });
    push_window_event(window(), SDL_EVENT_WINDOW_CLOSE_REQUESTED);
    co_await frames(3);
    CHECK(Ironcast::current().get_window(window_id()) != nullptr);
    CHECK_EQ(Ironcast::current().window_count(), size_t{2});
}

// close() removes the window on a later frame.
IRONCAST_TEST_CO(TwoWindows, "window", "close") {
    const uint64_t id = window_id();
    window().close();
    CHECK(Ironcast::current().get_window(id) != nullptr);
    co_await frames(2);
    CHECK(Ironcast::current().get_window(id) == nullptr);
}

// A handled event doesn't reach ImGui; an unhandled one does.
IRONCAST_TEST_CO(TwoWindows, "window", "handled_event_skips_imgui") {
    bool handle = true;
    Connection connection = window().on_event().connect([&handle](Event& event) {
        if (event.sdl.type == SDL_EVENT_KEY_DOWN) {
            event.handled = handle;
        }
    });
    push_key(window(), SDLK_A, SDL_SCANCODE_A, true);
    co_await frames(2);
    CHECK(!key_down(window(), ImGuiKey_A));

    handle = false;
    push_key(window(), SDLK_A, SDL_SCANCODE_A, true);
    co_await frames(2);
    CHECK(key_down(window(), ImGuiKey_A));

    push_key(window(), SDLK_A, SDL_SCANCODE_A, false);
    co_await frames(2);
    CHECK(!key_down(window(), ImGuiKey_A));
}

// set_size() resizes the window on a later frame: a resize event, the new size, and the root laid out to it.
IRONCAST_TEST_CO(TwoWindows, "window", "set_size") {
    Recorder recorder(window());
    window().set_size(640, 480);
    co_await frames(3);
    CHECK(recorder.saw(SDL_EVENT_WINDOW_RESIZED));
    CHECK_EQ(window().width(), 640);
    CHECK_EQ(window().height(), 480);
    CHECK_EQ(scene().width(), 640.0f);
    CHECK_EQ(scene().height(), 480.0f);
}

// set_title() renames the window on a later frame.
IRONCAST_TEST_CO(TwoWindows, "window", "set_title") {
    CHECK_EQ(window().title(), name());
    window().set_title("Renamed");
    co_await frames(2);
    CHECK_EQ(window().title(), std::string("Renamed"));
    CHECK_EQ(std::string(SDL_GetWindowTitle(window().backend()->handle())), std::string("Renamed"));
}

// on_draw() runs once per frame.
IRONCAST_TEST_CO(TwoWindows, "window", "on_draw_every_frame") {
    int draws = 0;
    Connection connection = window().on_draw().connect([&draws] { draws += 1; });
    co_await frames(5);
    CHECK_NEAR(draws, 5, 1);
}

// on_draw_background() runs once per frame with the window's rectangle.
IRONCAST_TEST_CO(TwoWindows, "window", "on_draw_background") {
    int draws = 0;
    ImVec2 min;
    ImVec2 max;
    Connection connection = window().on_draw_background().connect([&](ImDrawList&, ImVec2 from, ImVec2 to) {
        draws += 1;
        min = from;
        max = to;
    });
    co_await frames(5);
    CHECK_NEAR(draws, 5, 1);
    CHECK(min.x == 0.0f && min.y == 0.0f);
    CHECK(max.x == static_cast<float>(window().backend()->width()));
    CHECK(max.y == static_cast<float>(window().backend()->height()));
}

// create_texture() gives an id ImGui can draw; destroy_texture() frees it, and ignores ImTextureID_Invalid.
IRONCAST_TEST_CO(TwoWindows, "window", "texture") {
    const Image image(2, 2, std::vector<std::byte>(16, std::byte{255}));
    GPUBackend& backend = *window().backend();
    backend.make_current();
    const ImTextureID texture = backend.create_texture(image);
    CHECK(texture != ImTextureID_Invalid);
    Connection connection = window().on_draw_background().connect([texture](ImDrawList& list, ImVec2 min, ImVec2) {
        list.AddImage(texture, min, ImVec2(min.x + 2.0f, min.y + 2.0f));
    });
    co_await frames(2);
    connection.disconnect();
    backend.make_current();
    backend.destroy_texture(texture);
    backend.destroy_texture(ImTextureID_Invalid);
    co_await frames(1);
}
