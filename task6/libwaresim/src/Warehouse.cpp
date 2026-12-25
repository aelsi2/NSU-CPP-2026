#include <LibWareSim/Warehouse.hpp>

using namespace ware;

Warehouse::Warehouse(const WarehouseConfig &config)
    : config(config),
      receivingDock(config.receivingSlots),
      storageZone(config.racks, config.storageTerminals),
      packingZone(config.tables),
      shippingZone(config.shippingSlots),
      scheduler(config.maxDelay()) {}

Warehouse::~Warehouse() { stop(); }

void Warehouse::start() {
  if (!loaders.empty()) {
    return;
  }
  for (int id = 0; id < config.loaders; ++id) {
    loaders.push_back(std::make_unique<Loader>(id, scheduler, config));
  }
  for (int i = 0; i < config.managers; ++i) {
    managers.push_back(std::make_unique<Manager>(*this));
  }
}

void Warehouse::stop() {
  for (auto &manager : managers) {
    manager->requestStop();
  }
  for (auto &loader : loaders) {
    loader->requestStop();
  }
}

bool Warehouse::tryAddUnloadTask(std::vector<Pallet> pallets) {
  if (pallets.empty()) {
    return false;
  }
  auto slot = receivingDock.arrive(pallets);
  if (!slot) {
    return false;
  }
  scheduler.pushTask(std::make_shared<UnloadTask>(*slot, receivingDock, storageZone, config));
  return true;
}

void Warehouse::addInventoryTask(std::vector<WareKind> kinds) {
  auto task = std::make_shared<InventoryTask>(std::move(kinds), storageZone, config);
  scheduler.pushTask(std::move(task));
}

OrderId Warehouse::addOrder(const Order &order, int maxLoaders) {
  OrderId id = orders.create(order);
  scheduler.pushTask(
      std::make_shared<PickOrderTask>(id, order, maxLoaders, storageZone, packingZone, shippingZone, orders, config));
  return id;
}

bool Warehouse::tryAddShipTask(int city, int palletCapacity) {
  return palletCapacity > 0 && shippingZone.arrive(city, palletCapacity).has_value();
}

OrderReport Warehouse::makeOrderReport(std::size_t bins) const { return orders.report(bins); }

LoaderReport Warehouse::makeLoaderReport() const {
  LoaderReport report;
  std::size_t resting = 0;
  for (const auto &loader : loaders) {
    report.loaders.push_back(loader->getStats());
    if (report.loaders.back().isResting) {
      resting++;
    }
  }
  if (!report.loaders.empty()) {
    report.restingPercentage = static_cast<double>(resting) / static_cast<double>(report.loaders.size());
  }
  return report;
}
