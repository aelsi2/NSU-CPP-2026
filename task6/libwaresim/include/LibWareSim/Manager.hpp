#ifndef __LIBWARESIM_MANAGER_HPP__
#define __LIBWARESIM_MANAGER_HPP__

#include <stop_token>
#include <thread>

namespace ware {

class Warehouse;

class Manager {
 public:
  Manager(Warehouse &warehouse);

  void requestStop() { thread.request_stop(); }
  void printOrderReport() const;
  void printLoaderReport() const;

 private:
  void run(std::stop_token stop);

  Warehouse &warehouse;
  std::jthread thread;
};

}  // namespace ware
#endif  // __LIBWARESIM_MANAGER_HPP__
