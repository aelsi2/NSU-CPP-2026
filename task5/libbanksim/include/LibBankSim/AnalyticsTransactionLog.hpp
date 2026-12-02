#ifndef __LIBBANKSIM_ANALYTICSTRANSACTIONLOG_HPP__
#define __LIBBANKSIM_ANALYTICSTRANSACTIONLOG_HPP__

#include "LibBankSim/Analytics.hpp"
#include "LibBankSim/TransactionLog.hpp"

namespace bank {
namespace analytics {

class AnalyticsTransactionLog : public TransactionLog {
 public:
  AnalyticsTransactionLog(TransactionSet &transactionSet, TransactionLog &mainLog)
      : transactionSet(transactionSet), mainLog(mainLog) {}

  void printTransfer(DateTime, Integer, Integer, Money) override;
  void printWithdraw(DateTime, Integer, Money) override;
  void printDeposit(DateTime, Integer, Money) override;

 private:
  Integer transactionId = 0;
  TransactionSet &transactionSet;
  TransactionLog &mainLog;
};
}  // namespace analytics
}  // namespace bank

#endif  // __LIBBANKSIM_ANALYTICSTRANSACTIONLOG_HPP__
