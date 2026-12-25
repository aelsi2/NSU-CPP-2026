#ifndef __LIBWARESIM_RECEIVINGDOCK_HPP__
#define __LIBWARESIM_RECEIVINGDOCK_HPP__

#include <LibWareSim/Time.hpp>
#include <LibWareSim/Wares.hpp>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <vector>

namespace ware {

typedef int ReceivingSlotId;

class ReceivingDock {
 public:
  ReceivingDock(int slots);

  std::optional<ReceivingSlotId> arrive(std::vector<Pallet> pallets);
  void release(ReceivingSlotId slotId);

  bool enter(ReceivingSlotId slotId, Duration timeout);
  void leave(ReceivingSlotId slotId);

  std::optional<Pallet> unloadPallet(ReceivingSlotId slotId);
  void bringBack(ReceivingSlotId slotId, Pallet pallet);
  bool confirmUnload(ReceivingSlotId slotId);

 private:
  struct Slot {
    bool hasTruck = false;
    bool hasTask = false;
    int numLoadersInTruck = 0;
    int originalPalletCount = 0;
    int confirmedPalletCount = 0;
    std::vector<Pallet> pallets;
  };

  std::mutex mutex;
  std::condition_variable changed;
  std::vector<Slot> slots;
};

}  // namespace ware

#endif  // __LIBWARESIM_RECEIVINGDOCK_HPP__
