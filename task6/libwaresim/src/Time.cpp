#include <LibWareSim/Time.hpp>

#include <condition_variable>
#include <mutex>

using namespace ware;

void ware::sleepFor(std::stop_token stop, Duration duration) {
  std::mutex mutex;
  std::condition_variable_any condition;
  std::unique_lock lock(mutex);
  condition.wait_for(lock, stop, duration, [] { return false; });
}

