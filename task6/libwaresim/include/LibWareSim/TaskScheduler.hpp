#ifndef __LIBWARESIM_TASKSCHEDULER_HPP__
#define __LIBWARESIM_TASKSCHEDULER_HPP__

#include <LibWareSim/Tasks.hpp>
#include <any>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace ware {

class TaskScheduler;

class TakenTask {
 public:
  TakenTask(TaskScheduler &scheduler, std::shared_ptr<Task> task) : task(std::move(task)), scheduler(scheduler) {}

  TakenTask(TakenTask &&) = default;
  ~TakenTask();

  TaskType getType() const { return task->getType(); }
  TaskResult advance(std::any &progress) {
    lastResult = task->advance(progress);
    return lastResult;
  }

 private:
  std::shared_ptr<Task> task;
  TaskScheduler &scheduler;
  TaskResult lastResult = TaskResult::Advance;
};

class TaskScheduler {
 public:
  TaskScheduler(Duration retryDelay) : retryDelay(retryDelay) {}

  void pushTask(std::shared_ptr<Task> task);
  std::optional<TakenTask> getTask();

 private:
  friend class TakenTask;

  void releaseTask(const std::shared_ptr<Task> &task, TaskResult result);

  const Duration retryDelay;
  std::mutex mutex;
  std::vector<std::shared_ptr<Task>> activeTaskSet;
  std::deque<std::shared_ptr<Task>> taskQueue;
};

}  // namespace ware

#endif  // __LIBWARESIM_TASKSCHEDULER_HPP__
