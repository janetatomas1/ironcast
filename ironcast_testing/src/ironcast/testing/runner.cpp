#include <algorithm>
#include <cstdlib>
#include <exception>
#include <format>
#include <iostream>
#include <string_view>
#include <vector>

#include <SDL3/SDL.h>

#include "ironcast/ironcast.hpp"
#include "ironcast/plugin.hpp"
#include "ironcast/testing/check.hpp"
#include "ironcast/testing/runner.hpp"

namespace ironcast::testing {
    // Runs one test: lets it set up the app, runs its body once it starts, then ends the app. Not in the
    // anonymous namespace: Test befriends it.
    class Runner : public Plugin {
        Test& test_;
        Task task_;
        // The body and steps not yet finished; the app exits when it drops to 0.
        int pending_ = 0;

        // Records what the body or a step threw as a failure.
        static void report(std::exception_ptr exception) {
            try {
                std::rethrow_exception(exception);
            } catch (const RequireFailed&) {
                // Already recorded by REQUIRE.
            } catch (const std::exception& e) {
                fail(std::format("uncaught exception: {}", e.what()));
            } catch (...) {
                fail("uncaught exception");
            }
        }

        // Runs step after delay dispatches, recording a failed REQUIRE or an exception as a failure.
        void post(Ironcast& app, uint64_t delay, fu2::unique_function<void()> step) {
            pending_ += 1;
            app.add_action([&app, this, step = std::move(step)]() mutable {
                try {
                    step();
                } catch (...) {
                    report(std::current_exception());
                }
                if (--pending_ == 0) {
                    app.exit();
                }
            }, delay);
        }

    public:
        explicit Runner(Test& test) : test_(test) {}

        void install(Ironcast& app) override {
            app.set_backend_factory(test_.backend());
            test_.start_ = [&app, this](uint64_t delay) {
                pending_ += 1;
                app.add_action([&app, this] {
                    task_ = test_.run();
                    task_.handle.promise().onDone = [&app, this] {
                        if (const auto exception = task_.handle.promise().exception) {
                            report(exception);
                        }
                        if (--pending_ == 0) {
                            app.exit();
                        }
                    };
                    task_.handle.resume();
                }, delay);
            };
            test_.after_ = [&app, this](uint64_t frames, fu2::unique_function<void()> step) {
                post(app, frames, std::move(step));
            };
            test_.setup(app);
        }
    };

    namespace {
        // Failed checks of the running test; any makes it fail.
        int failures = 0;

        // Function-local: tests register from static initializers in other translation units, which may
        // run before a namespace-scope vector in this file has been constructed.
        std::vector<std::unique_ptr<Test>>& registry() {
            static std::vector<std::unique_ptr<Test>> tests;
            return tests;
        }

        const std::vector<std::unique_ptr<Test>>& tests() {
            return registry();
        }

        int run_test(int argc, char** argv, Test& test, bool visible) {
            // Before the app: SDL starts with it. Offscreen windows still render (OpenGL through EGL).
            if (!visible) {
                SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
            }
            auto& app = Ironcast::app(argc, argv);
            app.add_plugin<Runner>(test);
            app.exec();

            if (failures > 0) {
                std::cout << std::format("FAILED {} ({} failed checks)\n", test.name(), failures);
                return 1;
            }
            std::cout << std::format("PASSED {}\n", test.name());
            return 0;
        }
    }

    void fail(std::string_view message, std::source_location location) {
        failures += 1;
        std::cerr << std::format("{}:{}: {}\n", location.file_name(), location.line(), message);
    }

    void add_test(std::string name, std::unique_ptr<Test> test) {
        test->name_ = std::move(name);
        registry().push_back(std::move(test));
    }

    int run(int argc, char** argv) {
        const bool flag = argc == 3 && std::string_view(argv[2]) == "--visible";
        if (argc != 2 && !flag) {
            std::cerr << std::format("usage: {} --list | <name> [--visible]\n", argc > 0 ? argv[0] : "tests");
            return 2;
        }
        // IRONCAST_TEST_VISIBLE=1 does the same as --visible, for runs through CTest.
        const char* env = std::getenv("IRONCAST_TEST_VISIBLE");
        const bool visible = flag || (env != nullptr && std::string_view(env) == "1");

        const std::string_view arg = argv[1];
        const auto& all = tests();
        if (arg == "--list") {
            for (const auto& test : all) {
                std::cout << test->name() << '\n';
            }
            return 0;
        }

        const auto it = std::find_if(
            all.begin(),
            all.end(),
            [arg](const auto& test) {
                return test->name() == arg;
            }
        );
        if (it == all.end()) {
            std::cerr << std::format("no test named {} (see --list)\n", arg);
            return 1;
        }
        return run_test(argc, argv, **it, visible);
    }
}
