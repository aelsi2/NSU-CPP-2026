#ifndef __LIBWARESIM_WAREHOUSE_HPP__
#define __LIBWARESIM_WAREHOUSE_HPP__

#include <LibWareSim/Loader.hpp>
#include <LibWareSim/Manager.hpp>
#include <memory>
#include <vector>

namespace ware {

struct LoaderReport {
  std::vector<LoaderStats> loaders;
  double restingPercentage = 0;
};

class Warehouse {
 public:
  Warehouse(const WarehouseConfig &config);
  ~Warehouse();

  void start();
  void stop();

  bool tryAddUnloadTask(std::vector<Pallet> pallets);
  void addInventoryTask(std::vector<WareKind> kinds);
  OrderId addOrder(const Order &order, int maxLoaders);
  bool tryAddShipTask(int city, int palletCapacity);

  OrderReport makeOrderReport(std::size_t bins) const;
  LoaderReport makeLoaderReport() const;

  const WarehouseConfig &getConfig() const { return config; }

 private:
  const WarehouseConfig config;
  ReceivingDock receivingDock;
  StorageZone storageZone;
  PackingZone packingZone;
  ShippingZone shippingZone;
  OrderDatabase orders;
  TaskScheduler scheduler;
  std::vector<std::unique_ptr<Loader>> loaders;
  std::vector<std::unique_ptr<Manager>> managers;
};

}  // namespace ware

#endif  // __LIBWARESIM_WAREHOUSE_HPP__
