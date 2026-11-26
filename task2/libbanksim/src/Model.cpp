#include <LibBankSim/Data.hpp>
#include <LibBankSim/Model.hpp>

#include "LibBankSim/Printer.hpp"
using namespace bank;

namespace {
static Real rateForPeriod(Real rate, Period period) {
  switch (period) {
    case Period::Day:
      return rate / 365.0;
    case Period::Month:
      return rate / 12.0;
    case Period::QuarterYear:
      return rate / 3.0;
    case Period::HalfYear:
      return rate / 2.0;
    case Period::Year:
      return rate;
    default:
      return rate;
  }
}
}  // namespace

namespace bank {

TransactionResult Account::deposit(DateTime dateTime, Real amount) {
  Real newBalance = bankRound(balance + amount);
  if (newBalance > balanceLimit) {
    return TransactionResult::ToBalanceTooHigh;
  }
  balance = newBalance;
  TransactionLog::printDeposit(dateTime, uid, amount);
  return TransactionResult::OK;
}

TransactionResult Account::withdraw(DateTime dateTime, Real amount) {
  Real newBalance = bankRound(balance - amount);
  if (newBalance < 0) {
    return TransactionResult::FromBalanceTooLow;
  }
  balance = newBalance;
  updateMinBalance();
  TransactionLog::printWithdraw(dateTime, uid, amount);
  return TransactionResult::OK;
}

TransactionResult Account::transfer(DateTime dateTime, Account &to, Real amount) {
  Real newFromBalance = bankRound(balance - amount);
  if (newFromBalance < 0) {
    return TransactionResult::FromBalanceTooLow;
  }
  Real newToBalance = bankRound(balance + amount);
  if (newToBalance > to.balanceLimit) {
    return TransactionResult::ToBalanceTooHigh;
  }
  balance = newFromBalance;
  to.balance = newToBalance;
  updateMinBalance();
  TransactionLog::printTransfer(dateTime, uid, to.uid, amount);
  return TransactionResult::OK;
}

void Account::updateMinBalance() {
  if (balance < minBalance.day) {
    minBalance.day = balance;
  }
  if (balance < minBalance.month) {
    minBalance.month = balance;
  }
  if (balance < minBalance.quarterYear) {
    minBalance.quarterYear = balance;
  }
  if (balance < minBalance.halfYear) {
    minBalance.halfYear = balance;
  }
  if (balance < minBalance.year) {
    minBalance.year = balance;
  }
}

Real Account::getMinBalance(Period period) const {
  switch (period) {
    case Period::Day:
      return minBalance.day;
    case Period::Month:
      return minBalance.month;
    case Period::QuarterYear:
      return minBalance.quarterYear;
    case Period::HalfYear:
      return minBalance.halfYear;
    case Period::Year:
      return minBalance.year;
    default:
      return balance;
  }
}

void Account::resetMinBalance(Period period) {
  switch (period) {
    case Period::Day:
      minBalance.day = balance;
      break;
    case Period::Month:
      minBalance.month = balance;
      break;
    case Period::QuarterYear:
      minBalance.quarterYear = balance;
      break;
    case Period::HalfYear:
      minBalance.halfYear = balance;
      break;
    case Period::Year:
      minBalance.year = balance;
      break;
    default:
      break;
  }
}

TransactionResult Deposit::payout(DateTime dateTime, Account &clientAccount, Account &bankAccount) {
  Real balance;
  switch (payoutType) {
    case PayoutType::MinBalance:
      balance = clientAccount.getMinBalance(payoutPeriod);
      break;
    default:
    case PayoutType::CurrentBalance:
      balance = clientAccount.getCurrentBalance();
      break;
  }
  Real payoutAmount = balance * rateForPeriod(rate, payoutPeriod);
  if (payoutAmount < 0) {
    return TransactionResult::OK;
  }
  return bankAccount.transfer(dateTime, clientAccount, payoutAmount);
}

TransactionResult Credit::charge(DateTime dateTime, Account &clientAccount, Account &bankAccount) {
  Real chargeAmount = (amount - clientAccount.getCurrentBalance()) * rateForPeriod(rate, chargePeriod);
  if (chargeAmount < 0) {
    return TransactionResult::OK;
  }
  return clientAccount.transfer(dateTime, bankAccount, chargeAmount);
}

}  // namespace bank
