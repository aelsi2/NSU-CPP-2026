#include <LibWareSim/Warehouse.hpp>

#include "LibWareSim/WarehouseConfig.hpp"
using namespace ware;

int main() {
  static WarehouseConfig config;// = WarehouseConfig::random(Duration{100});
  static Warehouse warehouse(config);
  warehouse.start();
  std::binary_semaphore shutdown_sem(0);
  shutdown_sem.acquire();
  return 0;
}
