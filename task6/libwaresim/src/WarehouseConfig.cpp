#include <LibWareSim/WarehouseConfig.hpp>

using namespace ware;

WarehouseConfig WarehouseConfig::random(Duration timeUnit) {
  WarehouseConfig config;
  config.timeUnit = timeUnit;
  config.loaders = RandomGenerator::getRandom(2, 250);
  config.managers = RandomGenerator::getRandom(1, 20);
  config.receivingSlots = RandomGenerator::getRandom(4, 40);
  config.shippingSlots = RandomGenerator::getRandom(4, 40);
  config.racks = RandomGenerator::getRandom(10, 500);
  config.storageTerminals = RandomGenerator::getRandom(1, 10);
  config.tables = RandomGenerator::getRandom(2, 20);
  config.cities = RandomGenerator::getRandom(3, 5);
  return config;
}
