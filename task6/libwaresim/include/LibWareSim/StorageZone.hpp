#ifndef __LIBWARESIM_STORAGEZONE_HPP__
#define __LIBWARESIM_STORAGEZONE_HPP__

#include <LibWareSim/Time.hpp>
#include <LibWareSim/Wares.hpp>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <semaphore>
#include <vector>

namespace ware {

struct PalletAddress {
  int rack = 0;
  int shelf = 0;
  int place = 0;
};

struct TargetPallet {
  PalletAddress address;
  int amount = 0;
};

struct SourcePallet {
  PalletAddress address;
  int amount = 0;
};

struct PalletInfo {
  PalletAddress address;
  int amount = 0;
};

struct WaresTotals {
  int received = 0;
  int packing = 0;
  int loaded = 0;
  int shipped = 0;
};

struct WaresReport {
  WareKind kind = WareKind::Light;
  int stored = 0;
  WaresTotals totals;
  std::vector<PalletInfo> pallets;
};

class StorageZone {
 public:
  StorageZone(int racks, int terminals);

  std::optional<std::vector<TargetPallet>> reserveSpace(Pallet pallet, Duration timeout);
  void commitReservedSpace(const std::vector<TargetPallet> &targets);

  std::optional<SourcePallet> takeOut(WareKind kind);
  void putBack(PalletAddress &cell, WareCount amountLeft);

  void markLoaded(WareKind kind, WareCount amount);
  void markShipped(WareKind kind, WareCount amount);

  WaresReport makeReport(WareKind kind) const;

  bool lockTerminal(Duration timeout);
  void unlockTerminal();

 private:
  struct Cell {
    PalletAddress address;
    WareKind kind = WareKind::Light;
    int amount = 0;
    int reservedSpace = 0;
    bool taken = false;

    bool isEmpty() const { return amount == 0 && reservedSpace == 0 && !taken; }
  };

  struct Shelf {
    std::vector<Cell> cells;
  };

  struct Rack {
    std::vector<Shelf> shelves;
  };

  std::optional<std::vector<TargetPallet>> planPlacement(Pallet pallet) const;

  Cell &findCell(const PalletAddress &address);
  const Cell &findCell(const PalletAddress &address) const;

  mutable std::mutex mutex;
  std::condition_variable spaceFreed;
  std::vector<Rack> racks;
  ByWareKind<WaresTotals> totals;
  std::counting_semaphore<10> terminals;
};

}  // namespace ware
#endif // __LIBWARESIM_STORAGEZONE_HPP__
