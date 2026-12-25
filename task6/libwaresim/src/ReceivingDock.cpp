#include <LibWareSim/ReceivingDock.hpp>

using namespace ware;

ReceivingDock::ReceivingDock(int slots) : slots(static_cast<std::size_t>(slots)) {}

std::optional<ReceivingSlotId> ReceivingDock::arrive(std::vector<Pallet> pallets) {
  std::lock_guard lock(mutex);
  for (std::size_t slotIndex = 0; slotIndex < slots.size(); slotIndex++) {
    auto &slot = slots[slotIndex];
    if (!slot.hasTruck && !slot.hasTask) {
      slot.hasTruck = true;
      slot.hasTask = true;
      slot.numLoadersInTruck = 0;
      slot.originalPalletCount = pallets.size();
      slot.confirmedPalletCount = 0;
      slot.pallets = std::move(pallets);
      return slotIndex;
    }
  }
  return std::nullopt;
}

void ReceivingDock::release(ReceivingSlotId slotId) {
  std::unique_lock lock(mutex);
  Slot &slot = slots[slotId];
  slot.hasTask = false;
}

bool ReceivingDock::enter(ReceivingSlotId slotId, Duration timeout) {
  std::unique_lock lock(mutex);
  Slot &slot = slots[slotId];
  if (!slot.hasTruck) {
    return false;
  }
  bool occupied = false;
  changed.wait_for(lock, timeout, [&] {
    if (slot.hasTruck && slot.numLoadersInTruck < 3) {
      slot.numLoadersInTruck++;
      occupied = true;
      return true;
    }
    return false;
  });
  changed.notify_all();
  return occupied;
}

void ReceivingDock::leave(ReceivingSlotId slotId) {
  std::unique_lock lock(mutex);
  Slot &slot = slots[slotId];
  slot.numLoadersInTruck--;
  changed.notify_all();
}

std::optional<Pallet> ReceivingDock::unloadPallet(ReceivingSlotId slotId) {
  std::lock_guard lock(mutex);
  Slot &slot = slots[slotId];
  if (slot.pallets.empty()) {
    return std::nullopt;
  }
  auto pallet = slot.pallets.back();
  slot.pallets.pop_back();
  return pallet;
}

void ReceivingDock::bringBack(ReceivingSlotId slotId, Pallet pallet) {
  std::lock_guard lock(mutex);
  Slot &slot = slots[slotId];
  slot.pallets.push_back(pallet);
}

bool ReceivingDock::confirmUnload(ReceivingSlotId slotId) {
  std::lock_guard lock(mutex);
  Slot &slot = slots[slotId];
  slot.confirmedPalletCount++;
  if (slot.confirmedPalletCount == slot.originalPalletCount) {
    slot.hasTruck = false;
    return true;
  }
  return false;
}
