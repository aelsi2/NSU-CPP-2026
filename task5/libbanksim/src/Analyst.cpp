#include "LibBankSim/Analyst.hpp"

#include <set>
#include <unordered_map>

#include "LibBankSim/Analytics.hpp"

using namespace bank;
using namespace analytics;

namespace {
constexpr Real RegularClientPercentage = 0.1;

struct ClientVisitCount {
  Integer visitCount = 0;
  Integer clientId = 0;

  auto operator<=>(const ClientVisitCount &other) const = default;
};
}  // namespace

void Analyst::printActivity(Integer clientId, Date from, Date to) {
  auto start = activitySet.lower_bound(ClientActivity::Key{from, clientId});
  auto end = activitySet.upper_bound(ClientActivity::Key{to, clientId});

  for (auto it = start; it != end; it++) {
    const auto &[key, activity] = *it;
    if (key.clientId != clientId) {
      continue;
    }
    eventLog.analyticsClientActivity(key.date, activity);
  }
}

void Analyst::printTransactions(Date date, TransactionCriterion criterion, Money amount) {
  auto start = transactionSet.lower_bound(Transaction{DateTime{date, Time{0, 0}}, 0, 0});
  auto end = transactionSet.lower_bound(Transaction{DateTime{date + 1, Time{0, 0}}, 0, 0});

  for (auto it = start; it != end; it++) {
    const Transaction &transaction = *it;
    switch (criterion) {
      case TransactionCriterion::AmountGreater:
        if (transaction.amount <= amount) {
          continue;
        }
        break;
      case TransactionCriterion::AmountLess:
        if (transaction.amount >= amount) {
          continue;
        }
        break;
      case TransactionCriterion::AmountEquals:
        if (!moneyEquals(transaction.amount, amount)) {
          continue;
        }
        break;
    }
    eventLog.analyticsTransactionAmount(*it);
  }
}

void Analyst::printLastTransactions(int count) {
  for (auto it = transactionSet.rbegin(); it != transactionSet.rend() && count > 0; it++, count--) {
    eventLog.analyticsTransaction(*it);
  }
}

void Analyst::printRegularClients(Date from, Date to) {
  auto start = activitySet.lower_bound(ClientActivity::Key{from, 0});
  auto end = activitySet.lower_bound(ClientActivity::Key{to + 1, 0});

  std::unordered_map<Integer, ClientVisitCount> clientVisitCounts;

  for (auto it = start; it != end; it++) {
    const auto &[key, activity] = *it;
    clientVisitCounts[key.clientId].visitCount++;
  }

  std::set<ClientVisitCount> clientVisitCountsSorted;
  for (auto it = clientVisitCounts.begin(); it != clientVisitCounts.end(); it++) {
    const auto &[key, visitCount] = *it;
    clientVisitCountsSorted.insert({.visitCount = visitCount.visitCount, .clientId = key});
  }

  int printCount = database.getNumClients() * RegularClientPercentage;
  for (auto it = clientVisitCountsSorted.begin(); it != clientVisitCountsSorted.end() && printCount > 0;
       it++, printCount--) {
    Client *client = database.getClient(it->clientId);
    assert(client && "Client not found");
    eventLog.analyticsregularClient(client->name, it->visitCount);
  }
}

void Analyst::printRepeatedVisits(Date a, Date b) {
  auto aStart = activitySet.lower_bound(ClientActivity::Key{a, 0});
  auto aEnd = activitySet.lower_bound(ClientActivity::Key{a + 1, 0});

  for (auto it = aStart; it != aEnd; it++) {
    const auto &[key, activity] = *it;
    if (activitySet.find(ClientActivity::Key{b, key.clientId}) == activitySet.end()) {
      continue;
    }
    Client *client = database.getClient(key.clientId);
    assert(client && "Client not found");
    eventLog.analyticsrepeatedClient(client->name);
  }
}
