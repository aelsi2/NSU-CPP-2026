#ifndef __LIBBANKSIM_PRINTER_HPP__
#define __LIBBANKSIM_PRINTER_HPP__

#include "LibBankSim/Data.hpp"
#include "LibBankSim/TransactionLog.hpp"

namespace bank {

class StderrTransactionLog : public TransactionLog {
 public:
  void printTransfer(DateTime, Integer, Integer, Money) override;
  void printWithdraw(DateTime, Integer, Money) override;
  void printDeposit(DateTime, Integer, Money) override;

  static StderrTransactionLog instance;
};

}  // namespace bank

#endif  // __LIBBANKSIM_PRINTER_HPP__
