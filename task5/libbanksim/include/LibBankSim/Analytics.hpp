#ifndef __LIBBANKSIM_ANALYTICS_HPP__
#define __LIBBANKSIM_ANALYTICS_HPP__

#include <flat_set>
#include <map>

#include "LibBankSim/Data.hpp"

namespace bank {

namespace analytics {

enum class OperationType {
  CheckBalance,
  AccountRequest,
  CloseAccount,
  WithdrawFunds,
  TopUpFunds,
  LoanRequest,
  CreditCardRequest,
  CreditCardReceive,
  DepositRequest,
  DebitCardRequest,
  DebitCardReceive,
  CurrencyExchange,
};

struct ClientOperation {
  auto operator<=>(const ClientOperation &other) const = default;

  Time time;
  OperationType operation;
};

using ClientOpSet = std::flat_set<ClientOperation>;

struct ClientActivity {
  struct Key {
    Date date;
    Integer clientId;

    auto operator<=>(const Key &other) const = default;
  };

  ClientOpSet operations;
};

using ClientActivitySet = std::map<ClientActivity::Key, ClientActivity>;

struct Transaction {
  DateTime dateTime;
  Money amount;
  Integer uid;

  auto operator<=>(const Transaction &other) const = default;
};

using TransactionSet = std::flat_set<Transaction>;

enum class TransactionCriterion {
  AmountGreater,
  AmountLess,
  AmountEquals,
};

}  // namespace analytics

}  // namespace bank

#endif  // __LIBBANKSIM_ANALYTICS_HPP__
