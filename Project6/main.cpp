#include <atomic>
#include <chrono>
#include <iostream>
#include <locale>
#include <syncstream>
#include <thread>
#include <cstdint>

#include "bounded_queue.h"
#include "producer.h"

using namespace std;
using namespace std::chrono;

int main() {
    BoundedQueue<std::uint16_t> q;
    std::atomic_bool stop{ false };

    Task prod = producer(q, stop);

    const int N = 200; 

    std::jthread consumer([&] {
        for (int i = 0; i < N; ++i) {
            auto value = q.pop_blocking();

            if (i % 20 == 0) {
                std::osyncstream(cout)
                    << "[consumer] got = " << value
                    << ", queue size ≈ " << q.size() << '\n';
            }

            std::this_thread::sleep_for(5ms);
        }
        });

    consumer.join();
    stop.store(true, std::memory_order_relaxed);

    std::this_thread::sleep_for(2ms);

    std::osyncstream(cout)
        << "Demo finished. Queue size = " << q.size() << '\n';

    return 0;
}
