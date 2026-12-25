#ifndef __LIBWARESIM_TASKS_HPP__
#define __LIBWARESIM_TASKS_HPP__

#include <LibWareSim/OrderDatabase.hpp>
#include <LibWareSim/PackingZone.hpp>
#include <LibWareSim/ReceivingDock.hpp>
#include <LibWareSim/ShippingZone.hpp>
#include <LibWareSim/StorageZone.hpp>
#include <LibWareSim/WarehouseConfig.hpp>
#include <LibWareSim/Wares.hpp>
#include <any>
#include <mutex>
#include <vector>

namespace ware {

enum class TaskType : int {
  Unload = 0,
  Inventory = 1,
  PickOrder = 2,
};

constexpr std::size_t NumTaskTypes = 3;
constexpr TaskType TaskTypes[NumTaskTypes] = {
    TaskType::Unload,
    TaskType::Inventory,
    TaskType::PickOrder,
};

const char *taskTypeToString(TaskType type);

template <typename T>
class ByTaskType {
 public:
  using iterator = T *;
  using const_iterator = const T *;

  T &operator[](TaskType kind) { return items[static_cast<std::size_t>(kind)]; }
  const T &operator[](TaskType kind) const { return items[static_cast<std::size_t>(kind)]; }
  T &operator[](std::size_t index) { return items[index]; }
  const T &operator[](std::size_t index) const { return items[index]; }
  std::size_t size() const { return NumTaskTypes; }

  constexpr iterator begin() noexcept { return items; }
  constexpr iterator end() noexcept { return items + NumTaskTypes; }
  constexpr const_iterator begin() const noexcept { return items; }
  constexpr const_iterator end() const noexcept { return items + NumTaskTypes; }
  constexpr const_iterator cbegin() const noexcept { return items; }
  constexpr const_iterator cend() const noexcept { return items + NumTaskTypes; }

 private:
  T items[NumTaskTypes]{};
};

enum class TaskResult {
  Advance,
  Complete,
  Defer,
};

class Task {
 public:
  Task(TaskType type, int maxWorkers);
  virtual ~Task() = default;

  Task(const Task &) = delete;
  Task &operator=(const Task &) = delete;

  virtual TaskResult advance(std::any &workerState) = 0;

  TaskType getType() const { return type; }

 private:
  friend class TaskScheduler;

  const TaskType type;
  const int maxNumLoaders;
  int numLoaders = 0;
  Clock::time_point deferredUntil{};
  bool isFinished = false;
};

class UnloadTask : public Task {
 public:
  UnloadTask(ReceivingSlotId slot, ReceivingDock &dock, StorageZone &storage, const WarehouseConfig &config);
  ~UnloadTask();

  TaskResult advance(std::any &progress) override;

 private:
  ReceivingSlotId dockSlotIndex;
  ReceivingDock &receivingDock;
  StorageZone &storageZone;
  const WarehouseConfig &config;
};

class InventoryTask : public Task {
 public:
  InventoryTask(std::vector<WareKind> kinds, StorageZone &storage, const WarehouseConfig &config);

  TaskResult advance(std::any &progress) override;

 private:
  std::vector<WareKind> kinds;
  StorageZone &storageZone;
  const WarehouseConfig &config;

  std::vector<WaresReport> reports;
  bool holdingTerminal = false;
};

class PickOrderTask : public Task {
 public:
  PickOrderTask(OrderId orderId, const Order &order, int maxLoaders, StorageZone &storage, PackingZone &packing,
                ShippingZone &shipping, OrderDatabase &orders, const WarehouseConfig &config);

  TaskResult advance(std::any &progress) override;

 private:
  bool hasWork();

  const OrderId orderId;
  const int destinationCity;
  StorageZone &storageZone;
  PackingZone &packingZone;
  ShippingZone &shippingZone;
  OrderDatabase &orderDatabase;
  const WarehouseConfig &config;

  std::mutex mutex;
  ByWareKind<WareCount> unclaimedCounts;
  std::vector<CargoPallet> ready;
  int total = 0;
  int loaded = 0;
};

}  // namespace ware

#endif  // __LIBWARESIM_TASKS_HPP__
