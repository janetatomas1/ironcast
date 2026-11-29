#pragma once

#include <concepts>
#include <cstdint>
#include <memory>
#include <string>

#include <function2/function2.hpp>

#include <ironcast/gpubackend.hpp>
#include <ironcast/signal.hpp>
#include <ironcast/testing/task.hpp>
#include <ironcast/widget.hpp>
#include <ironcast/windowconfig.hpp>

namespace ironcast {
    class Ironcast;
}

namespace ironcast::testing {
    // One test: a body run inside a running app. It assumes nothing about the app: setup() adds whatever the
    // test needs (windows, plugins, ...) and calls start() once it is ready. Usually written with
    // IRONCAST_TEST; derive from it (as a fixture) to set up the app differently.
    class Test {
        std::string name_;
        fu2::unique_function<void(uint64_t)> start_;
        fu2::unique_function<void(uint64_t, fu2::unique_function<void()>)> after_;

        // Sets the name, so fixtures need no constructor.
        friend void add_test(std::string name, std::unique_ptr<Test> test);
        // Sets start_ and after_.
        friend class Runner;

    public:
        virtual ~Test() = default;

        [[nodiscard]] const std::string& name() const;
        // Makes the backend of every window the test opens; the runner sets it before setup(). Default: OpenGL
        // (offscreen unless the run is --visible); return a NullBackend to test without rendering.
        [[nodiscard]] virtual BackendFactory backend() const;
        // Prepares the app, then calls start(). Default: nothing to prepare, the body runs right away.
        virtual void setup(Ironcast& app);
        // The checks, for a test that runs in one frame.
        virtual void body() {}
        // The checks, for a test that waits for frames (co_await frames(n)). Default: body().
        virtual Task run();

    protected:
        // co_await frames(n) continues n frames later; 1 = the next frame, after this one's layout.
        static Frames frames(uint64_t count) {
            return {count};
        }
        // Runs the body after delay dispatches. Called once, from setup() or anything it connected.
        void start(uint64_t delay = 0);
        // Runs step frames later (1 = next frame, after this frame's layout), from the body or another step.
        // The app exits once the body and every step have run.
        void after(uint64_t frames, fu2::unique_function<void()> step);
    };

    // The default fixture: one window, headless (NullBackend), whose root widget is make_scene(); the body
    // runs once the scene has been laid out. Override config() for another window, setup() for more.
    class WindowTest : public Test {
        // Dispatches between the window opening and the body: the root widget is swapped in, then laid out.
        static constexpr uint64_t settleFrames = 2;

        uint64_t windowId_ = 0;
        Connection windowAdded_;

    public:
        void setup(Ironcast& app) override;
        // The test's window. Default: 1280x720, not maximized, titled with the test's name.
        [[nodiscard]] virtual WindowConfig config() const;
        // Builds the root widget of the test's window.
        [[nodiscard]] virtual std::unique_ptr<Widget> make_scene() = 0;
        // The test's window, valid in body().
        [[nodiscard]] uint64_t window_id() const;
    };

    // A WindowTest whose window shows a Scene, reachable from the body as scene().
    template<std::derived_from<Widget> Scene>
    class SceneTest : public WindowTest {
        Scene* scene_ = nullptr;

    public:
        std::unique_ptr<Widget> make_scene() override {
            auto scene = std::make_unique<Scene>();
            scene_ = scene.get();
            return scene;
        }

        // Valid in body(); the window owns it.
        Scene& scene() {
            return *scene_;
        }
    };

    // What IRONCAST_TEST derives from: a widget becomes SceneTest<widget> (the default fixture), a Test
    // subclass (own fixture) is used as it is.
    template<typename Fixture>
    struct FixtureBase {
        static_assert(
            std::derived_from<Fixture, Test>,
            "IRONCAST_TEST: the fixture must derive from either Widget or ironcast::testing::Test"
        );
        using type = Fixture;
    };

    template<std::derived_from<Widget> Fixture>
    struct FixtureBase<Fixture> {
        using type = SceneTest<Fixture>;
    };

    template<typename Fixture>
    using TestBase = typename FixtureBase<Fixture>::type;
}
