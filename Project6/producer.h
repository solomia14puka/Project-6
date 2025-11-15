#pragma once

#include <atomic>
#include <cstdint>
#include "task.h"
#include "bounded_queue.h"

Task producer(BoundedQueue<std::uint16_t>& q, std::atomic_bool& stopFlag);

