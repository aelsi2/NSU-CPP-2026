#include <LibWareSim/ShippingZone.hpp>

using namespace ware;

ShippingZone::ShippingZone(int slots) : slots(static_cast<std::size_t>(slots)) {}

std::optional<ShippingSlotId> ShippingZone::arrive(int city, int palletCapacity) {
  std::optional<std::size_t> result;
  {
    std::lock_guard lock(mutex);
    for (std::size_t i = 0; i < slots.size(); ++i) {
      if (!slots[i].truckPresent) {
        slots[i] = Slot{true, false, city, palletCapacity, {}};
        result = i;
        break;
      }
    }
  }
  changed.notify_all();
  return result;
}

std::optional<ShippingSlotId> ShippingZone::enter(int destinationCity, Duration timeout) {
  std::unique_lock lock(mutex);
  std::optional<std::size_t> result;
  changed.wait_for(lock, timeout, [&] {
    for (std::size_t i = 0; i < slots.size(); ++i) {
      Slot &slot = slots[i];
      if (slot.truckPresent && !slot.busy && slot.city == destinationCity) {
        result = i;
        slot.busy = true;
        return true;
      }
    }
    return false;
  });
  return result;
}

std::vector<CargoPallet> ShippingZone::load(ShippingSlotId slotIndex, CargoPallet pallet) {
  std::vector<CargoPallet> departed;
  {
    std::lock_guard lock(mutex);
    Slot &slot = slots[slotIndex];
    slot.loadedPallets.push_back(pallet);
    slot.busy = false;
    if (static_cast<int>(slot.loadedPallets.size()) >= slot.palletteCapacity) {
      departed = std::move(slot.loadedPallets);
      slot = Slot{};
    }
  }
  changed.notify_all();
  return departed;
}
