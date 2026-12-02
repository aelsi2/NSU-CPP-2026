#include "LibBankSim/AnalyticsTransactionLog.hpp"

#include "LibBankSim/Analytics.hpp"

using namespace bank;
using namespace analytics;

void AnalyticsTransactionLog::printTransfer(DateTime dateTime, Integer fromId, Integer toId, Money amount) {
  transactionSet.insert(Transaction{dateTime, amount, ++transactionId});
  mainLog.printTransfer(dateTime, fromId, toId, amount);
}

void AnalyticsTransactionLog::printWithdraw(DateTime dateTime, Integer accountId, Money amount) {
  transactionSet.insert(Transaction{dateTime, amount, ++transactionId});
  mainLog.printWithdraw(dateTime, accountId, amount);
}

void AnalyticsTransactionLog::printDeposit(DateTime dateTime, Integer accountId, Money amount) {
  transactionSet.insert(Transaction{dateTime, amount, ++transactionId});
  mainLog.printDeposit(dateTime, accountId, amount);
}
