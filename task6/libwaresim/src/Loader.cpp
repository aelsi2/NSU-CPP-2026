#include <LibWareSim/Loader.hpp>
#include <LibWareSim/WarehouseConfig.hpp>
#include <iostream>
#include <syncstream>

#include "LibWareSim/Tasks.hpp"
using namespace ware;

Loader::Loader(LoaderId id, TaskScheduler &scheduler, WarehouseConfig config)
    : id(id),
      scheduler(scheduler),
      config(config),
      thread([this](std::stop_token stop) { run(stop); }),
      stats{.id = id, .completedTasks = {}} {}

LoaderStats Loader::getStats() const {
  std::lock_guard lock(mutex);
  return stats;
}

void Loader::run(std::stop_token stop) {
  while (!stop.stop_requested()) {
    auto task = scheduler.getTask();
    if (!task) {
      rest(stop);
      continue;
    }
    std::osyncstream(std::cout) << "W" << id << ": got task " << taskTypeToString(task->getType()) << "\n";

    std::any progress;
    TaskResult result = TaskResult::Advance;
    while (!stop.stop_requested()) {
      result = task->advance(progress);
      if (result != TaskResult::Advance) {
        break;
      }
      sleepFor(stop, config.randomDelay());
    }

    if (result == TaskResult::Complete) {
      std::lock_guard lock(mutex);
      ++stats.completedTasks[task->getType()];
    }
  }
}

void Loader::rest(std::stop_token stop) {
  {
    std::lock_guard lock(mutex);
    stats.isResting = true;
  }
  const auto start = Clock::now();
  sleepFor(stop, config.maxDelay());
  const auto elapsed = std::chrono::duration_cast<Duration>(Clock::now() - start);

  {
    std::lock_guard lock(mutex);
    stats.isResting = false;
    stats.restedDuration += elapsed;
  }
}
