#ifndef __LIBWARESIM_ORDERDATABASE_HPP__
#define __LIBWARESIM_ORDERDATABASE_HPP__

#include <LibWareSim/Time.hpp>
#include <LibWareSim/Wares.hpp>
#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>

namespace ware {

struct Order {
  int city = 0;
  ByWareKind<WareCount> goods{};
};

struct Histogram {
  Duration binWidth{0};
  std::vector<std::size_t> bins;
};

struct OrderReport {
  Histogram completionTime;
  int waiting = 0;
  int inAssembly = 0;
  int activeAssembly = 0;
  int partiallyShipped = 0;
  int fullyShipped = 0;
};

typedef std::uint64_t OrderId;

class OrderDatabase {
 public:
  OrderId create(const Order &order);
  void join(OrderId id);
  void leave(OrderId id);
  void markShipped(OrderId id, WareCount amount);

  OrderReport report(std::size_t bins) const;

 private:
  struct Record {
    WareCount totalWares = 0;
    WareCount shippedWares = 0;
    int numActiveLoaders = 0;
    bool started = false;
    Instant timeCreated;
    std::optional<Duration> timeToComplete;
  };

  mutable std::mutex mutex;
  std::vector<Record> records;
};

}  // namespace ware

#endif  // __LIBWARESIM_ORDERDATABASE_HPP__
