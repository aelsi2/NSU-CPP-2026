#ifndef __LIBWARESIM_WAREHOUSECONFIG_HPP__
#define __LIBWARESIM_WAREHOUSECONFIG_HPP__

#include <LibWareSim/Time.hpp>
#include <LibWareSim/RandomGenerator.hpp>

namespace ware {

struct WarehouseConfig {
  Duration timeUnit{100};
  int loaders = 16;
  int managers = 2;
  int receivingSlots = 8;
  int shippingSlots = 8;
  int racks = 50;
  int storageTerminals = 4;
  int tables = 6;
  int cities = 4;

  static WarehouseConfig random(Duration timeUnit);

  Duration maxDelay() const { return 5 * timeUnit; }
  Duration randomDelay() const { return RandomGenerator::getRandom(1, 5) * timeUnit; }
};
}  // namespace ware

#endif  // __LIBWARESIM_WAREHOUSECONFIG_HPP__
