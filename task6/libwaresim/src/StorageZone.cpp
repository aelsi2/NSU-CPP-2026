#include <LibWareSim/RandomGenerator.hpp>
#include <LibWareSim/StorageZone.hpp>
#include <LibWareSim/Wares.hpp>
#include <algorithm>

using namespace ware;

StorageZone::StorageZone(int rackCount, int terminalCount) : terminals(terminalCount) {
  constexpr int NumPlacesPerShelf = 10;
  for (int rackIndex = 0; rackIndex < rackCount; ++rackIndex) {
    Rack rack = Rack(std::vector<Shelf>());
    const int shelfCount = RandomGenerator::getRandom(1, 6);
    for (int shelfIndex = 0; shelfIndex < shelfCount; ++shelfIndex) {
      Shelf shelf = Shelf(std::vector<Cell>());
      for (int placeIndex = 0; placeIndex < NumPlacesPerShelf; ++placeIndex) {
        PalletAddress address(rackIndex, shelfIndex, placeIndex);
        shelf.cells.push_back(Cell(address));
      }
      rack.shelves.push_back(std::move(shelf));
    }
    racks.push_back(std::move(rack));
  }
}

std::optional<std::vector<TargetPallet>> StorageZone::planPlacement(Pallet pallet) const {
  std::vector<TargetPallet> placements;
  int left = pallet.amount;

  const auto put = [&](const Cell &cell) {
    const int free = Pallet::capacity(pallet.kind) - cell.amount - cell.reservedSpace;
    const int amount = std::min(left, free);
    if (amount > 0) {
      placements.push_back({cell.address, amount});
      left -= amount;
    }
  };

  // first fill out partially filled pallets
  for (std::size_t rackIndex = 0; rackIndex < racks.size() && left > 0; rackIndex++) {
    const Rack &rack = racks[rackIndex];
    for (std::size_t shelfIndex = 0; shelfIndex < rack.shelves.size() && left > 0; shelfIndex++) {
      const Shelf &shelf = rack.shelves[shelfIndex];
      for (std::size_t cellIndex = 0; cellIndex < shelf.cells.size() && left > 0; cellIndex++) {
        const Cell &cell = shelf.cells[cellIndex];
        if (!cell.isEmpty() && !cell.taken && cell.kind == pallet.kind) {
          put(cell);
        }
      }
    }
  }

  // then move on to the empty ones
  for (std::size_t rackIndex = 0; rackIndex < racks.size() && left > 0; rackIndex++) {
    const Rack &rack = racks[rackIndex];
    for (std::size_t shelfIndex = 0; shelfIndex < rack.shelves.size() && left > 0; shelfIndex++) {
      const Shelf &shelf = rack.shelves[shelfIndex];
      for (std::size_t cellIndex = 0; cellIndex < shelf.cells.size() && left > 0; cellIndex++) {
        const Cell &cell = shelf.cells[cellIndex];
        if (cell.isEmpty()) {
          put(cell);
        }
      }
    }
  }

  if (left > 0) {
    return std::nullopt;
  }
  return placements;
}

std::optional<std::vector<TargetPallet>> StorageZone::reserveSpace(Pallet pallet, Duration timeout) {
  std::unique_lock lock(mutex);
  std::optional<std::vector<TargetPallet>> targets;
  const bool found = spaceFreed.wait_for(lock, timeout, [&] {
    targets = planPlacement(pallet);
    return targets.has_value();
  });
  if (!found) {
    return std::nullopt;
  }
  for (const TargetPallet &placement : *targets) {
    Cell &cell = findCell(placement.address);
    cell.kind = pallet.kind;
    cell.reservedSpace += placement.amount;
  }
  totals[pallet.kind].received += pallet.amount;
  return targets;
}

void StorageZone::commitReservedSpace(const std::vector<TargetPallet> &placements) {
  std::lock_guard lock(mutex);
  for (const TargetPallet &placement : placements) {
    Cell &cell = findCell(placement.address);
    cell.amount += placement.amount;
    cell.reservedSpace -= placement.amount;
  }
}

std::optional<SourcePallet> StorageZone::takeOut(WareKind kind) {
  std::lock_guard lock(mutex);
  for (std::size_t rackIndex = 0; rackIndex < racks.size(); rackIndex++) {
    Rack &rack = racks[rackIndex];
    for (std::size_t shelfIndex = 0; shelfIndex < rack.shelves.size(); shelfIndex++) {
      Shelf &shelf = rack.shelves[shelfIndex];
      for (std::size_t cellIndex = 0; cellIndex < shelf.cells.size(); cellIndex++) {
        Cell &cell = shelf.cells[cellIndex];
        if (cell.kind == kind && cell.amount > 0 && cell.reservedSpace == 0 && !cell.taken) {
          cell.taken = true;
          totals[kind].packing += cell.amount;
          return SourcePallet(cell.address, cell.amount);
        }
      }
    }
  }
  return std::nullopt;
}

void StorageZone::putBack(PalletAddress &address, WareCount amountLeft) {
  {
    std::lock_guard lock(mutex);
    Cell &cell = findCell(address);
    totals[cell.kind].packing -= amountLeft;
    cell.amount = amountLeft;
    cell.taken = false;
  }
  spaceFreed.notify_all();
}

void StorageZone::markLoaded(WareKind kind, WareCount amount) {
  std::lock_guard lock(mutex);
  totals[kind].packing -= amount;
  totals[kind].loaded += amount;
}

void StorageZone::markShipped(WareKind kind, WareCount amount) {
  std::lock_guard lock(mutex);
  totals[kind].loaded -= amount;
  totals[kind].shipped += amount;
}

WaresReport StorageZone::makeReport(WareKind kind) const {
  std::lock_guard lock(mutex);
  WaresReport report;
  report.kind = kind;
  report.totals = totals[kind];
  for (std::size_t rackIndex = 0; rackIndex < racks.size(); rackIndex++) {
    const Rack &rack = racks[rackIndex];
    for (std::size_t shelfIndex = 0; shelfIndex < rack.shelves.size(); shelfIndex++) {
      const Shelf &shelf = rack.shelves[shelfIndex];
      for (std::size_t cellIndex = 0; cellIndex < shelf.cells.size(); cellIndex++) {
        const Cell &cell = shelf.cells[cellIndex];
        if (cell.kind == kind && cell.amount > 0 && !cell.taken) {
          report.stored += cell.amount;
          report.pallets.push_back({cell.address, cell.amount});
        }
      }
    }
  }
  return report;
}

bool StorageZone::lockTerminal(Duration timeout) { return terminals.try_acquire_for(timeout); }

void StorageZone::unlockTerminal() { terminals.release(); }

StorageZone::Cell &StorageZone::findCell(const PalletAddress &address) {
  return racks[address.rack].shelves[address.shelf].cells[address.place];
}

const StorageZone::Cell &StorageZone::findCell(const PalletAddress &address) const {
  return racks[address.rack].shelves[address.shelf].cells[address.place];
}
