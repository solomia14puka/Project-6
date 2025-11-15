#pragma once

#include <coroutine>
#include <exception>

struct Task {
    struct promise_type {
        Task get_return_object() {
            return Task{
                std::coroutine_handle<promise_type>::from_promise(*this)
            };
        }
        std::suspend_never initial_suspend() noexcept { return {}; } 
        std::suspend_never final_suspend()   noexcept { return {}; } 
        void return_void() noexcept {}
        void unhandled_exception() { std::terminate(); }
    };

    std::coroutine_handle<promise_type> h{};

    Task() = default;
    explicit Task(std::coroutine_handle<promise_type> handle) : h(handle) {}

    Task(Task&& other) noexcept : h(other.h) { other.h = {}; }
    Task& operator=(Task&& other) noexcept {
        if (this != &other) {
            if (h) h.destroy();
            h = other.h;
            other.h = {};
        }
        return *this;
    }

    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

    ~Task() {
        if (h) h.destroy();
    }
};

