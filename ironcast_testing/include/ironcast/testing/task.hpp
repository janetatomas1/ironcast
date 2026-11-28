#pragma once

#include <coroutine>
#include <exception>
#include <utility>

namespace ironcast::testing {
    // A test body as a coroutine. Starts suspended; resume() runs it up to its next co_await.
    struct Task {
        struct promise_type {
            Task get_return_object() {
                return Task(std::coroutine_handle<promise_type>::from_promise(*this));
            }
            std::suspend_always initial_suspend() noexcept { return {}; }
            std::suspend_always final_suspend() noexcept { return {}; }
            void return_void() noexcept {}
            void unhandled_exception() { std::terminate(); }
        };

        std::coroutine_handle<promise_type> handle;

        explicit Task(std::coroutine_handle<promise_type> handle) : handle(handle) {}
        Task(Task&& other) noexcept : handle(std::exchange(other.handle, {})) {}
        ~Task() {
            if (handle) {
                handle.destroy();
            }
        }
    };
}
