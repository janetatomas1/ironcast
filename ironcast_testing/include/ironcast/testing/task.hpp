#pragma once

#include <coroutine>
#include <cstdint>
#include <exception>
#include <utility>

#include <ironcast/ironcast.hpp>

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
