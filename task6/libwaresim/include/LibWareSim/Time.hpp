#ifndef __LIBWARESIM_TIME_HPP__
#define __LIBWARESIM_TIME_HPP__

#include <chrono>
#include <stop_token>

namespace ware {

using Clock = std::chrono::steady_clock;
using Instant = Clock::time_point;
using Duration = std::chrono::milliseconds;

void sleepFor(std::stop_token stop, Duration duration);

}  // namespace ware

#endif  // __LIBWARESIM_TIME_HPP__
