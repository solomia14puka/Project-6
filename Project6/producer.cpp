#include "producer.h"

#include <random>

Task producer(BoundedQueue<std::uint16_t>& q, std::atomic_bool& stopFlag) {
    std::mt19937 rng(12345);
    std::uniform_int_distribution<int> dist(1, 256);

    while (!stopFlag.load(std::memory_order_relaxed)) {
        co_await q.wait_if_full();

        std::uint16_t value = static_cast<std::uint16_t>(dist(rng));
        q.push(value);
    }
}
