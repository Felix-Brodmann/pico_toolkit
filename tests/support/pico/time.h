#pragma once

#include <chrono>
#include <cstdint>
#include <thread>

using absolute_time_t = std::chrono::steady_clock::time_point;
inline constexpr absolute_time_t nil_time{};

inline absolute_time_t get_absolute_time()
{
    return std::chrono::steady_clock::now();
}

inline absolute_time_t make_timeout_time_ms(std::uint32_t timeout_ms)
{
    return get_absolute_time() + std::chrono::milliseconds(timeout_ms);
}

inline std::int64_t absolute_time_diff_us(absolute_time_t from, absolute_time_t to)
{
    return std::chrono::duration_cast<std::chrono::microseconds>(to - from).count();
}

inline void sleep_ms(std::uint32_t duration_ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));
}
