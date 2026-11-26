#include <LibBankSim/Database.hpp>

#include "LibBankSim/Data.hpp"
#include "LibBankSim/Model.hpp"

using namespace bank;

PeriodResult BankDatabase::endPeriod(DateTime dateTime, Period period) {
  if (chargeCredits(dateTime, period, period == Period::QuarterYear) == PeriodResult::ClientDefault) {
    return PeriodResult::ClientDefault;
  }
  if (payoutDeposits(dateTime, period) == PeriodResult::BankDefault) {
    return PeriodResult::BankDefault;
  }
  resetMinima(period);
  return PeriodResult::OK;
}

PeriodResult BankDatabase::chargeCredits(DateTime dateTime, Period period, bool ignoreClientDefault) {
  for (std::size_t index = 0; index < clientCredits.size(); index++) {
    ClientCreditInfo &clientCredit = clientCredits[index];
    Account *clientAccount = accounts.find(clientCredit.uid);
    Credit *credit = credits.find(clientCredit.creditId);
    if (!clientAccount || !credit) {
      continue;
    }
    if (credit->chargePeriod != period) {
      continue;
    }
    if (Account *bankAccount = findBankAccount(clientAccount->currency)) {
      if (credit->charge(dateTime, *clientAccount, *bankAccount) == TransactionResult::FromBalanceTooLow &&
          !ignoreClientDefault) {
        return PeriodResult::ClientDefault;
      }
    }
  }
  return PeriodResult::OK;
}

PeriodResult BankDatabase::payoutDeposits(DateTime dateTime, Period period) {
  for (std::size_t index = 0; index < clientDeposits.size(); index++) {
    ClientDepositInfo &clientDeposit = clientDeposits[index];
    Account *clientAccount = accounts.find(clientDeposit.uid);
    Deposit *deposit = deposits.find(clientDeposit.depositId);
    if (!clientAccount || !deposit) {
      continue;
    }
    if (deposit->payoutPeriod != period) {
      continue;
    }
    if (Account *bankAccount = findBankAccount(clientAccount->currency)) {
      if (deposit->payout(dateTime, *clientAccount, *bankAccount) == TransactionResult::FromBalanceTooLow) {
        return PeriodResult::BankDefault;
      }
    }
  }
  return PeriodResult::OK;
}

void BankDatabase::resetMinima(Period period) {
  for (std::size_t index = 0; index < accounts.size(); index++) {
    Account &account = accounts[index];
    account.resetMinBalance(period);
  }
}

Account *BankDatabase::findBankAccount(Currency currency) {
  for (std::size_t index = 0; index < bankAccounts.size(); index++) {
    Integer uid = bankAccounts[index].uid;
    Account *account = accounts.find(uid);
    if (account && account->currency == currency) {
      return account;
    }
  }
  return nullptr;
}
