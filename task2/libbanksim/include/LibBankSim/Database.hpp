#ifndef __LIBBANKSIM_DATABASE_HPP__
#define __LIBBANKSIM_DATABASE_HPP__

#include <LibBankSim/Model.hpp>

namespace bank {

enum class PeriodResult {
  OK,
  ClientDefault,
  BankDefault,
};

class BankDatabase {
 public:
  PeriodResult endPeriod(DateTime dateTime, Period period);

 private:
  PeriodResult chargeCredits(DateTime dateTime, Period period, bool ignoreClientDefault = true);
  PeriodResult payoutDeposits(DateTime dateTime, Period period);
  void resetMinima(Period period);

  Account *findBankAccount(Currency currency);

  Table<Client> clients;
  Table<Account> accounts;
  Table<Deposit> deposits;
  Table<Credit> credits;

  Table<ClientDepositInfo> clientDeposits;
  Table<ClientCreditInfo> clientCredits;
  Table<BankAccount, 100> bankAccounts;
};

}  // namespace bank

#endif  // __LIBBANKSIM_DATABASE_HPP__
