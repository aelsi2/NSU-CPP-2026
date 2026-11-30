#ifndef __LIBBANKSIM_TRANSACTION_LOG_HPP__
#define __LIBBANKSIM_TRANSACTION_LOG_HPP__

#include "LibBankSim/Data.hpp"

namespace bank {

class TransactionLog {
 public:
  virtual void printTransfer(DateTime, Integer, Integer, Money) {}
  virtual void printWithdraw(DateTime, Integer, Money) {}
  virtual void printDeposit(DateTime, Integer, Money) {}
};

}  // namespace bank

#endif  // __LIBBANKSIM_TRANSACTION_LOG_HPP__
