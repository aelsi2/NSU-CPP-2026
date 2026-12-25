#include <LibWareSim/TaskScheduler.hpp>
#include <LibWareSim/Tasks.hpp>
#include <iostream>
#include <syncstream>

using namespace ware;

TakenTask::~TakenTask() {
  if (task) {
    scheduler.releaseTask(task, lastResult);
  }
}

void TaskScheduler::pushTask(std::shared_ptr<Task> task) {
  std::lock_guard lock(mutex);
  taskQueue.push_back(std::move(task));
}

std::optional<TakenTask> TaskScheduler::getTask() {
  std::lock_guard lock(mutex);
  Instant now = Clock::now();

  for (const auto &task : activeTaskSet) {
    if (task->deferredUntil <= now && task->numLoaders < task->maxNumLoaders) {
      task->numLoaders++;
      return TakenTask(*this, task);
    }
  }

  for (auto it = taskQueue.begin(); it != taskQueue.end(); ++it) {
    if ((*it)->deferredUntil <= now && (*it)->numLoaders < (*it)->maxNumLoaders) {
      auto task = *it;
      task->numLoaders++;
      taskQueue.erase(it);
      activeTaskSet.push_back(task);
      return TakenTask(*this, std::move(task));
    }
  }

  return std::nullopt;
}

void TaskScheduler::releaseTask(const std::shared_ptr<Task> &task, TaskResult result) {
  std::lock_guard lock(mutex);
  const int loadersLeft = --task->numLoaders;
  std::osyncstream(std::cout) << "ACTIVE: " << activeTaskSet.size() << "\n";
  std::osyncstream(std::cout) << "QUEUE: " << taskQueue.size() << "\n";

  if (task->isFinished) {
    return;
  }
  if (result == TaskResult::Complete) {
    task->isFinished = true;
    std::osyncstream(std::cout) << "FINISHED: " << taskTypeToString(task->getType()) << "\n";
    std::erase(activeTaskSet, task);
    return;
  }
  if (result == TaskResult::Defer) {
    task->deferredUntil = Clock::now() + retryDelay;
  }
  if (loadersLeft == 0) {
    std::erase(activeTaskSet, task);
    taskQueue.push_back(task);
  }
}
