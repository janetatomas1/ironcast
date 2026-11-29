#pragma once

#include <coroutine>
#include <exception>
#include <utility>

#include <function2/function2.hpp>

#include <ironcast/ironcast.hpp>

namespace ironcast::testing {
    // A test body as a coroutine. Starts suspended; resume() runs it up to its next co_await.
    struct Task {
        struct promise_type {
            // Called once the body has finished.
            fu2::unique_function<void()> onDone;
            // What the body threw, if anything.
            std::exception_ptr exception;

            Task get_return_object() {
                return Task(std::coroutine_handle<promise_type>::from_promise(*this));
            }
            std::suspend_always initial_suspend() noexcept { return {}; }
            // Calls onDone, then stays suspended: the Task still owns the finished coroutine.
            auto final_suspend() noexcept {
                struct Done : std::suspend_always {
                    void await_suspend(std::coroutine_handle<promise_type> handle) noexcept {
                        if (handle.promise().onDone) {
                            handle.promise().onDone();
                        }
                    }
                };
                return Done{};
            }
            void return_void() noexcept {}
            // Kept for the runner to report; the coroutine then finishes as usual (final_suspend).
            void unhandled_exception() noexcept { exception = std::current_exception(); }
        };

        std::coroutine_handle<promise_type> handle;

        Task() = default;
        explicit Task(std::coroutine_handle<promise_type> handle) : handle(handle) {}
        Task(Task&& other) noexcept : handle(std::exchange(other.handle, {})) {}
        Task& operator=(Task&& other) noexcept {
            std::swap(handle, other.handle);
            return *this;
        }
        ~Task() {
            if (handle) {
                handle.destroy();
            }
        }
    };

    // co_await Frames{n}: continues the coroutine n frames later.
    struct Frames {
        uint64_t count;

        bool await_ready() const noexcept { return count == 0; }
        void await_suspend(std::coroutine_handle<> handle) const {
            Ironcast::current().add_action([handle] { handle.resume(); }, count);
        }
        void await_resume() const noexcept {}
    };
}
