#ifndef __LIBBANKSIM_ANALYST_HPP__
#define __LIBBANKSIM_ANALYST_HPP__

#include "LibBankSim/Analytics.hpp"
#include "LibBankSim/EventLog.hpp"

namespace bank {
namespace analytics {

class Analyst {
 public:
  Analyst(ClientActivitySet &activitySet, TransactionSet &transactionSet, AccountDatabase &database, EventLog &eventLog)
      : activitySet(activitySet), transactionSet(transactionSet), database(database), eventLog(eventLog) {}

  void printActivity(Integer clientId, Date from, Date to);
  void printTransactions(Date date, TransactionCriterion criterion, Money amount);
  void printLastTransactions(int count);
  void printRegularClients(Date from, Date to);
  void printRepeatedVisits(Date a, Date b);

 private:
  ClientActivitySet &activitySet;
  TransactionSet &transactionSet;
  AccountDatabase &database;
  EventLog &eventLog;
};
}  // namespace analytics
}  // namespace bank

#endif  // __LIBBANKSIM_ANALYST_HPP__
