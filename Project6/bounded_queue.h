#pragma once

#include <atomic>
#include <condition_variable>
#include <coroutine>
#include <deque>
#include <mutex>

inline constexpr std::size_t kHoldThreshold = 32;

template <class T>
class BoundedQueue {
public:
    BoundedQueue() = default;

    class Awaiter {
    public:
        explicit Awaiter(BoundedQueue& q) : q_(q) {}

        bool await_ready() const noexcept {
            std::scoped_lock lk(q_.mx_);
            return q_.dq_.size() <= kHoldThreshold;
        }

        bool await_suspend(std::coroutine_handle<> h) noexcept {
            if (await_ready()) return false; 

            void* expected = nullptr;
            if (!q_.waiter_.compare_exchange_strong(
                expected, h.address(),
                std::memory_order_acq_rel, std::memory_order_relaxed)) {
                return true;
            }

            {
                std::scoped_lock lk(q_.mx_);
                if (q_.dq_.size() <= kHoldThreshold) {
                    q_.waiter_.store(nullptr, std::memory_order_release);
                    return false;
                }
            }
            return true;
        }

        void await_resume() const noexcept {}

    private:
        BoundedQueue& q_;
    };

    Awaiter wait_if_full() { return Awaiter{ *this }; }

    void push(const T& v) {
        {
            std::scoped_lock lk(mx_);
            dq_.push_back(v);
        }
        cv_.notify_one();
    }

    T pop_blocking() {
        std::unique_lock lk(mx_);
        cv_.wait(lk, [&] { return !dq_.empty(); });
        T v = dq_.front();
        dq_.pop_front();
        lk.unlock();

        try_resume_producer();
        return v;
    }

    std::size_t size() const {
        std::scoped_lock lk(mx_);
        return dq_.size();
    }

private:
    void try_resume_producer() {
        void* addr = waiter_.load(std::memory_order_acquire);
        if (!addr) return;

        bool can_resume = false;
        {
            std::scoped_lock lk(mx_);
            can_resume = (dq_.size() <= kHoldThreshold);
        }
        if (can_resume) {
            if (waiter_.exchange(nullptr, std::memory_order_acq_rel)) {
                std::coroutine_handle<>::from_address(addr).resume();
            }
        }
    }

    mutable std::mutex mx_;
    std::condition_variable cv_;
    std::deque<T> dq_;

    std::atomic<void*> waiter_{ nullptr };
};
