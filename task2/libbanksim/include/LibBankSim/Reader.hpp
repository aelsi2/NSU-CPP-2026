#ifndef __LIBBANKSIM_READER_HPP__
#define __LIBBANKSIM_READER_HPP__

#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Model.hpp"

namespace bank {

class ClientService {
 public:
  virtual EmployeeInfo::Type employeeType() const = 0;
  virtual Time requredTime() const = 0;
  virtual void handle(AccountDatabase &database) const = 0;
};

class CheckBalance : public ClientService {};

}  // namespace bank

#endif  // __LIBBANKSIM_READER_HPP__
