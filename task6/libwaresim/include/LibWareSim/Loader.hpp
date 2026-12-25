#ifndef __LIBWARESIM_LOADER_HPP__
#define __LIBWARESIM_LOADER_HPP__

#include <LibWareSim/TaskScheduler.hpp>
#include <LibWareSim/Tasks.hpp>
#include <LibWareSim/WarehouseConfig.hpp>
#include <mutex>
#include <stop_token>
#include <thread>

namespace ware {

typedef int LoaderId;

struct LoaderStats {
  LoaderId id = 0;
  ByTaskType<int> completedTasks;
  Duration restedDuration{0};
  bool isResting = false;
};

class Loader {
 public:
  Loader(LoaderId id, TaskScheduler &scheduler, WarehouseConfig config);

  void requestStop() { thread.request_stop(); }

  LoaderId getId() const { return id; }
  LoaderStats getStats() const;

 private:
  void run(std::stop_token stop);
  void rest(std::stop_token stop);

  const LoaderId id;
  TaskScheduler &scheduler;
  WarehouseConfig config;
  std::jthread thread;

  mutable std::mutex mutex;
  LoaderStats stats;
};

}  // namespace ware

#endif  // __LIBWARESIM_LOADER_HPP__
