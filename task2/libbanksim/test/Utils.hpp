#ifndef __LIBBANKSIM_TEST_UTILS_HPP__
#define __LIBBANKSIM_TEST_UTILS_HPP__

#include "LibBankSim/TransactionLog.hpp"

namespace bank {
class TestTransactionLog final : public TransactionLog {
 public:
  int transferCalls = 0;
  int withdrawCalls = 0;
  int depositCalls = 0;

  DateTime lastDateTime = DateTime::zero();
  Integer lastFromId = 0;
  Integer lastToId = 0;
  Integer lastAccountId = 0;
  Money lastAmount = 0.0;

  void printTransfer(DateTime dateTime, Integer fromId, Integer toId, Money amount) override {
    ++transferCalls;
    lastDateTime = dateTime;
    lastFromId = fromId;
    lastToId = toId;
    lastAmount = amount;
  }

  void printWithdraw(DateTime dateTime, Integer accountId, Money amount) override {
    ++withdrawCalls;
    lastDateTime = dateTime;
    lastAccountId = accountId;
    lastAmount = amount;
  }

  void printDeposit(DateTime dateTime, Integer accountId, Money amount) override {
    ++depositCalls;
    lastDateTime = dateTime;
    lastAccountId = accountId;
    lastAmount = amount;
  }
};
}  // namespace bank

#endif  // __LIBBANKSIM_TEST_UTILS_HPP__
