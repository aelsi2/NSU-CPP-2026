#ifndef __LIBWARESIM_PACKINGZONE_HPP__
#define __LIBWARESIM_PACKINGZONE_HPP__

#include <LibWareSim/Time.hpp>
#include <algorithm>
#include <semaphore>

namespace ware {

class PackingZone {
 public:
  explicit PackingZone(int tables) : tables(std::clamp(tables, 2, 20)) {}

  bool book(Duration timeout) { return tables.try_acquire_for(timeout); }
  void unbook() { tables.release(); }

 private:
  std::counting_semaphore<20> tables;
};

}  // namespace ware

#endif  // __LIBWARESIM_PACKINGZONE_HPP__
