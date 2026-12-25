#include <LibWareSim/Tasks.hpp>
#include <LibWareSim/Wares.hpp>
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <syncstream>
#include <utility>

#include "LibWareSim/ReceivingDock.hpp"

using namespace ware;

static const char *TaskStrings[NumTaskTypes] = {"Unload", "Inventory", "PickOrder"};
const char *ware::taskTypeToString(TaskType type) { return TaskStrings[static_cast<std::size_t>(type)]; }

namespace {

enum class UnloadStage {
  Take,
  Reserve,
  Move,
  Terminal,
  Complete,
};

struct UnloadWorkerState {
  UnloadStage stage = UnloadStage::Take;
  Pallet pallet;
  std::vector<TargetPallet> targets;
};

enum class PickOrderStage {
  Book,
  Claim,
  MarkInPacking,
  LogAtTable,
  Move,
  ReturnSource,
  LogReturn,
  MarkReady,
  OccupyTruck,
  Load,
  LogLoad,
  Leave,
};

struct PickOrderWorkerState {
  PickOrderStage stage = PickOrderStage::Book;
  SourcePallet sourcePallet;
  CargoPallet cargoPallet;
  int targetAmount = 0;
  std::size_t dock = 0;
  bool completed = false;
};

template <class T>
T &stateOf(std::any &state) {
  if (!state.has_value()) {
    state.emplace<T>();
  }
  return std::any_cast<T &>(state);
}

}  // namespace

Task::Task(TaskType type, int maxWorkers) : type(type), maxNumLoaders(maxWorkers) {}

UnloadTask::UnloadTask(ReceivingSlotId dockSlotIndex, ReceivingDock &receivingDock, StorageZone &storageZone,
                       const WarehouseConfig &config)
    : Task(TaskType::Unload, 10),
      dockSlotIndex(dockSlotIndex),
      receivingDock(receivingDock),
      storageZone(storageZone),
      config(config) {}

UnloadTask::~UnloadTask() { receivingDock.release(dockSlotIndex); }

TaskResult UnloadTask::advance(std::any &workerState) {
  auto &state = stateOf<UnloadWorkerState>(workerState);

  switch (state.stage) {
    case UnloadStage::Take: {
      if (!receivingDock.enter(dockSlotIndex, config.maxDelay())) {
        return TaskResult::Defer;
      }
      std::optional<Pallet> pallet = receivingDock.unloadPallet(dockSlotIndex);
      if (!pallet) {
        receivingDock.leave(dockSlotIndex);
        return TaskResult::Defer;
      }
      state.pallet = *pallet;
      state.stage = UnloadStage::Reserve;
      return TaskResult::Advance;
    }

    case UnloadStage::Reserve: {
      receivingDock.leave(dockSlotIndex);
      auto targets = storageZone.reserveSpace(state.pallet, config.maxDelay());
      if (!targets) {
        receivingDock.enter(dockSlotIndex, Duration::max());
        receivingDock.bringBack(dockSlotIndex, state.pallet);
        receivingDock.leave(dockSlotIndex);
        return TaskResult::Defer;
      }
      state.targets = std::move(*targets);
      state.stage = UnloadStage::Move;
      return TaskResult::Advance;
    }

    case UnloadStage::Move: {
      state.stage = UnloadStage::Terminal;
      return TaskResult::Advance;
    }

    case UnloadStage::Terminal: {
      if (storageZone.lockTerminal(config.maxDelay())) {
        storageZone.commitReservedSpace(state.targets);
        receivingDock.confirmUnload(dockSlotIndex);
        state.stage = UnloadStage::Complete;
        return TaskResult::Advance;
      }
      return TaskResult::Advance;
    }
    case UnloadStage::Complete: {
      storageZone.unlockTerminal();
      return TaskResult::Complete;
    }
    default:
      assert(false);
      return TaskResult::Advance;
  }
}

InventoryTask::InventoryTask(std::vector<WareKind> kinds, StorageZone &storage, const WarehouseConfig &config)
    : Task(TaskType::Inventory, 1), kinds(std::move(kinds)), storageZone(storage), config(config) {}

TaskResult InventoryTask::advance(std::any &) {
  if (!holdingTerminal) {
    if (!storageZone.lockTerminal(config.maxDelay())) {
      return TaskResult::Defer;
    }
    holdingTerminal = true;
    return TaskResult::Advance;
  }

  reports.push_back(storageZone.makeReport(kinds[reports.size()]));
  storageZone.unlockTerminal();
  holdingTerminal = false;

  if (reports.size() < kinds.size()) {
    return TaskResult::Advance;
  }
  return TaskResult::Complete;
}

PickOrderTask::PickOrderTask(OrderId orderId, const Order &order, int maxWorkers, StorageZone &storage,
                             PackingZone &packing, ShippingZone &shipping, OrderDatabase &orderDatabase,
                             const WarehouseConfig &config)
    : Task(TaskType::PickOrder, maxWorkers),
      orderId(orderId),
      destinationCity(order.city),
      storageZone(storage),
      packingZone(packing),
      shippingZone(shipping),
      orderDatabase(orderDatabase),
      config(config),
      unclaimedCounts(order.goods),
      total(std::accumulate(order.goods.begin(), order.goods.end(), 0)) {}

bool PickOrderTask::hasWork() {
  std::lock_guard lock(mutex);
  return !ready.empty() ||
         std::any_of(unclaimedCounts.begin(), unclaimedCounts.end(), [](int units) { return units > 0; });
}

TaskResult PickOrderTask::advance(std::any &workerState) {
  auto &state = stateOf<PickOrderWorkerState>(workerState);

  switch (state.stage) {
    case PickOrderStage::Book: {
      if (!hasWork() || !packingZone.book(config.maxDelay())) {
        return TaskResult::Defer;
      }
      orderDatabase.join(orderId);
      state.stage = PickOrderStage::Claim;
      return TaskResult::Advance;
    }

    case PickOrderStage::Claim: {
      std::lock_guard lock(mutex);
      if (!ready.empty()) {
        state.cargoPallet = ready.back();
        ready.pop_back();
        state.stage = PickOrderStage::OccupyTruck;
        return TaskResult::Advance;
      }
      for (WareKind kind : WareKinds) {
        WareCount &left = unclaimedCounts[kind];
        if (left == 0) {
          continue;
        }
        const auto source = storageZone.takeOut(kind);
        if (!source) {
          continue;
        }
        state.targetAmount = std::min(left, Pallet::capacity(kind));
        left -= state.targetAmount;
        state.sourcePallet = *source;
        state.cargoPallet = CargoPallet{orderId, kind, 0};
        state.stage = PickOrderStage::MarkInPacking;
        return TaskResult::Advance;
      }
      state.stage = PickOrderStage::Leave;
      return TaskResult::Advance;
    }

    case PickOrderStage::MarkInPacking: {
      state.stage = PickOrderStage::LogAtTable;
      return TaskResult::Advance;
    }

    case PickOrderStage::LogAtTable: {
      state.stage = PickOrderStage::Move;
      return TaskResult::Advance;
    }

    case PickOrderStage::Move: {
      if (state.sourcePallet.amount > 0 && state.cargoPallet.amount < state.targetAmount) {
        state.sourcePallet.amount--;
        state.cargoPallet.amount++;
        return TaskResult::Advance;
      }
      state.stage = PickOrderStage::ReturnSource;
      storageZone.putBack(state.sourcePallet.address, state.sourcePallet.amount);
      state.stage = PickOrderStage::LogReturn;
      return TaskResult::Advance;
    }

    case PickOrderStage::ReturnSource: {
      storageZone.putBack(state.sourcePallet.address, state.sourcePallet.amount);
      state.stage = PickOrderStage::LogReturn;
      return TaskResult::Advance;
    }

    case PickOrderStage::LogReturn: {
      if (state.cargoPallet.amount < state.targetAmount) {
        if (const auto next = storageZone.takeOut(state.cargoPallet.kind)) {
          state.sourcePallet = *next;
          state.stage = PickOrderStage::MarkInPacking;
          return TaskResult::Advance;
        }
        std::lock_guard lock(mutex);
        unclaimedCounts[state.cargoPallet.kind] += state.targetAmount - state.cargoPallet.amount;
      }
      state.stage = PickOrderStage::MarkReady;
      return TaskResult::Advance;
    }

    case PickOrderStage::MarkReady: {
      state.stage = PickOrderStage::OccupyTruck;
      return TaskResult::Advance;
    }

    case PickOrderStage::OccupyTruck: {
      constexpr int MaxAttempts = 5;
      for (int attempt = 0; attempt < MaxAttempts; attempt++) {
        if (const auto dock = shippingZone.enter(destinationCity, config.randomDelay())) {
          state.dock = *dock;
          state.stage = PickOrderStage::Load;
          return TaskResult::Advance;
        }
      }
      std::lock_guard lock(mutex);
      ready.push_back(state.cargoPallet);
      state.stage = PickOrderStage::Leave;
      return TaskResult::Advance;
    }

    case PickOrderStage::Load: {
      storageZone.markLoaded(state.cargoPallet.kind, state.cargoPallet.amount);
      for (const CargoPallet &pallet : shippingZone.load(state.dock, state.cargoPallet)) {
        storageZone.markShipped(pallet.kind, pallet.amount);
        orderDatabase.markShipped(pallet.orderId, pallet.amount);
      }
      std::lock_guard lock(mutex);
      loaded += state.cargoPallet.amount;
      state.completed = loaded == total;
      state.stage = PickOrderStage::LogLoad;
      return TaskResult::Advance;
    }

    case PickOrderStage::LogLoad: {
      state.stage = state.completed ? PickOrderStage::Leave : PickOrderStage::Claim;
      return TaskResult::Advance;
    }

    case PickOrderStage::Leave: {
      packingZone.unbook();
      orderDatabase.leave(orderId);
      return state.completed ? TaskResult::Complete : TaskResult::Defer;
    }
    default:
      assert(false);
      return TaskResult::Advance;
  }
}
