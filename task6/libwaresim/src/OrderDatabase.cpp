#include <LibWareSim/OrderDatabase.hpp>
#include <algorithm>
#include <numeric>

using namespace ware;

OrderId OrderDatabase::create(const Order &order) {
  const WareCount totalAmount = std::accumulate(order.goods.begin(), order.goods.end(), 0);

  std::lock_guard lock(mutex);
  Record record;
  record.totalWares = totalAmount;
  record.timeCreated = Clock::now();
  records.push_back(record);
  return records.size() - 1;
}

void OrderDatabase::join(OrderId id) {
  std::lock_guard lock(mutex);
  records[id].started = true;
  records[id].numActiveLoaders++;
}

void OrderDatabase::leave(OrderId id) {
  std::lock_guard lock(mutex);
  records[id].numActiveLoaders--;
}

void OrderDatabase::markShipped(OrderId id, WareCount amount) {
  std::lock_guard lock(mutex);
  Record &record = records[id];
  record.shippedWares += amount;
  if (record.shippedWares == record.totalWares) {
    record.timeToComplete = std::chrono::duration_cast<Duration>(Clock::now() - record.timeCreated);
  }
}

OrderReport OrderDatabase::report(std::size_t bins) const {
  std::lock_guard lock(mutex);
  OrderReport report;
  Duration longest{0};

  for (const Record &record : records) {
    if (record.timeToComplete) {
      report.fullyShipped++;
      longest = std::max(longest, *record.timeToComplete);
      continue;
    }
    if (record.shippedWares > 0) {
      report.partiallyShipped++;
    } else if (record.started) {
      report.inAssembly++;
    } else {
      report.waiting++;
    }
    if (record.numActiveLoaders > 0) {
      report.activeAssembly++;
    }
  }

  if (bins == 0) {
    return report;
  }
  report.completionTime.bins.assign(bins, 0);
  report.completionTime.binWidth = longest / static_cast<Duration::rep>(bins) + Duration{1};
  for (const Record &record : records) {
    if (record.timeToComplete) {
      std::size_t binIndex = static_cast<std::size_t>(*record.timeToComplete / report.completionTime.binWidth);
      report.completionTime.bins[binIndex]++;
    }
  }
  return report;
}
