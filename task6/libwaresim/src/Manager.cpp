#include <LibWareSim/Manager.hpp>
#include <LibWareSim/RandomGenerator.hpp>
#include <LibWareSim/Warehouse.hpp>
#include <iostream>
#include <syncstream>
#include <utility>
#include <vector>

#include "LibWareSim/Tasks.hpp"
using namespace ware;

namespace {

WareKind randomKind() {
  return WareKinds[static_cast<std::size_t>(RandomGenerator::getRandom(0, static_cast<int>(NumWareKinds) - 1))];
}

std::vector<Pallet> randomTruck() {
  std::vector<Pallet> pallets(static_cast<std::size_t>(RandomGenerator::getRandom(10, 100)));
  for (Pallet &pallet : pallets) {
    pallet.kind = randomKind();
    pallet.amount = RandomGenerator::getRandom(1, Pallet::capacity(pallet.kind));
  }
  return pallets;
}

Order randomOrder(int cities) {
  Order order;
  order.city = RandomGenerator::getRandom(0, cities - 1);
  for (WareKind kind : WareKinds) {
    order.goods[kind] = RandomGenerator::getRandom(0, 2 * Pallet::capacity(kind));
  }
  return order;
}

}  // namespace

Manager::Manager(Warehouse &warehouse) : warehouse(warehouse), thread([this](std::stop_token stop) { run(stop); }) {}

void Manager::run(std::stop_token stop) {
  constexpr int StepsBetweenReports = 10;
  int untilNextReport = StepsBetweenReports;
  const WarehouseConfig &config = warehouse.getConfig();
  while (!stop.stop_requested()) {
    switch (RandomGenerator::getRandom(0, 8)) {
      case 0:
      case 1: {  // in unload truck arrived
        warehouse.tryAddUnloadTask(randomTruck());
        std::osyncstream(std::cout) << "M: in truck arrived\n";
      } break;
      case 2:
      case 3: {  // inventory requested
        std::vector<WareKind> kinds{randomKind(), randomKind()};
        warehouse.addInventoryTask(std::move(kinds));
        std::osyncstream(std::cout) << "M: added inventory\n";
      } break;
      case 4: {  // order placed
        int maxWorkers = RandomGenerator::getRandom(1, 5);
        warehouse.addOrder(randomOrder(config.cities), maxWorkers);
        std::osyncstream(std::cout) << "M: added order\n";
      } break;
      case 5:
      case 6:
      case 7:
      case 8: {  // out shipping truck arrived
        int cityIndex = RandomGenerator::getRandom(0, config.cities - 1);
        int palletCapacity = RandomGenerator::getRandom(10, 100);
        warehouse.tryAddShipTask(cityIndex, palletCapacity);
        std::osyncstream(std::cout) << "M: out truck arrived\n";
      } break;
    }
    sleepFor(stop, RandomGenerator::getRandom(10, 50) * config.timeUnit);
    if (--untilNextReport == 0) {
      untilNextReport = StepsBetweenReports;
      printOrderReport();
      printLoaderReport();
    }
  }
}

void Manager::printOrderReport() const {
  OrderReport orderReport = warehouse.makeOrderReport(10);
  auto stream = std::osyncstream(std::cout);
  stream << "Histogram:\n";
  for (std::size_t i = 0; i < orderReport.completionTime.bins.size(); i++) {
    Duration min = orderReport.completionTime.binWidth * i;
    Duration max = orderReport.completionTime.binWidth * (i + 1);
    std::size_t amount = orderReport.completionTime.bins[i];
    stream << "[" << min << " - " << max << "] " << amount << "\n";
  }
  stream << "Waiting: " << orderReport.waiting << "\n";
  stream << "In assembly: " << orderReport.inAssembly << "\n";
  stream << "In active assembly: " << orderReport.activeAssembly << "\n";
  stream << "Partially shipped: " << orderReport.partiallyShipped << "\n";
  stream << "Fully shipped: " << orderReport.fullyShipped << "\n";
}

void Manager::printLoaderReport() const {
  LoaderReport loaderReport = warehouse.makeLoaderReport();
  auto stream = std::osyncstream(std::cout);
  stream << "Loaders:\n";
  for (const auto &loader : loaderReport.loaders) {
    stream << "[" << loader.id << "]\n";
    for (auto taskType : TaskTypes) {
      stream << "  " << taskTypeToString(taskType) << ": " << loader.completedTasks[taskType] << "\n";
    }
    stream << "  Resting: " << loader.restedDuration << "\n";
  }
  stream << "Resting: " << loaderReport.restingPercentage * 100 << "%\n";
}
