#ifndef __LIBWARESIM_SHIPPINGZONE_HPP__
#define __LIBWARESIM_SHIPPINGZONE_HPP__

#include <LibWareSim/OrderDatabase.hpp>
#include <LibWareSim/Time.hpp>
#include <LibWareSim/Wares.hpp>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <vector>

namespace ware {

struct CargoPallet {
  OrderId orderId = 0;
  WareKind kind = WareKind::Light;
  WareCount amount = 0;
};

typedef int ShippingSlotId;

class ShippingZone {
 public:
  ShippingZone(int slots);

  std::optional<ShippingSlotId> arrive(int destinationCity, int places);
  std::optional<ShippingSlotId> enter(int destinationCity, Duration timeout);
  std::vector<CargoPallet> load(ShippingSlotId slot, CargoPallet pallet);

 private:
  struct Slot {
    bool truckPresent = false;
    bool busy = false;
    int city;
    int palletteCapacity;
    std::vector<CargoPallet> loadedPallets;
  };

  std::mutex mutex;
  std::condition_variable changed;
  std::vector<Slot> slots;
};

}  // namespace ware

#endif  // __LIBWARESIM_SHIPPINGZONE_HPP__
