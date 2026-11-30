#include <LibBankSim/Data.hpp>
#include <LibBankSim/Model.hpp>

#include "LibBankSim/Printer.hpp"

#include "LibBankSim/TransactionLog.hpp"
using namespace bank;

namespace {

constexpr Real MaxBorrowPercentage = 0.8;

static Real rateForPeriod(Real rate, Period period) {
  switch (period) {
    case Period::Day:
      return rate / 365.0;
    case Period::Month:
      return rate / 12.0;
    case Period::QuarterYear:
      return rate / 4.0;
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

TransactionResult Account::topUp(DateTime dateTime, Money amount, TransactionLog &transactionLog) {
  Money newBalance = bankRound(balance + amount);
  if (newBalance > maxBalanceLimit) {
    return TransactionResult::ToBalanceTooHigh;
  }
  balance = newBalance;
  transactionLog.printDeposit(dateTime, uid, amount);
  return TransactionResult::OK;
}

TransactionResult Account::withdraw(DateTime dateTime, Money amount, TransactionLog &transactionLog) {
  if (getAvailableBalance() < amount) {
    return TransactionResult::FromBalanceTooLow;
  }
  balance = bankRound(balance - amount);
  updateMinBalance();
  transactionLog.printWithdraw(dateTime, uid, amount);
  return TransactionResult::OK;
}

TransactionResult Account::transfer(DateTime dateTime, Account &to, Money amount, TransactionLog &transactionLog) {
  if (getAvailableBalance() < amount) {
    return TransactionResult::FromBalanceTooLow;
  }
  Money newFromBalance = bankRound(balance - amount);
  Money newToBalance = bankRound(to.balance + amount);
  if (newToBalance > to.maxBalanceLimit) {
    return TransactionResult::ToBalanceTooHigh;
  }
  balance = newFromBalance;
  to.balance = newToBalance;
  updateMinBalance();
  transactionLog.printTransfer(dateTime, uid, to.uid, amount);
  return TransactionResult::OK;
}

bool Account::borrow(DateTime dateTime, Account &to, Money &amount, TransactionLog &transactionLog) {
  Money maxBorrow = bankRound(getAvailableBalance() * MaxBorrowPercentage);
  if (amount <= maxBorrow) {
    Money newToBalance = bankRound(to.balance + amount);
    if (newToBalance > to.maxBalanceLimit) {
      return false;
    }
    to.balance = newToBalance;
    borrowed = bankRound(borrowed + amount);
    transactionLog.printTransfer(dateTime, uid, to.uid, amount);
    amount = 0;
    return true;
  }
  if (moneyEquals(maxBorrow, 0)) {
    return false;
  }
  borrowed = maxBorrow;
  to.balance = bankRound(to.balance + maxBorrow);
  transactionLog.printTransfer(dateTime, uid, to.uid, maxBorrow);
  amount = bankRound(amount - maxBorrow);
  return false;
}

TransactionResult Account::unborrow(DateTime dateTime, Account &from, Money &shortage, TransactionLog &transactionLog) {
  shortage = bankRound(borrowed - from.getAvailableBalance());
  if (from.getAvailableBalance() < borrowed) {
    return TransactionResult::FromBalanceTooLow;
  }
  from.balance = bankRound(balance - borrowed);
  transactionLog.printTransfer(dateTime, from.uid, uid, borrowed);
  borrowed = 0;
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

Money Account::getMinBalance(Period period) const {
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

TransactionResult Deposit::payout(DateTime dateTime, Account &clientAccount, Account &bankAccount, Money &shortage, TransactionLog &transactionLog) {
  Money balance;
  switch (payoutType) {
    case PayoutType::MinBalance:
      balance = clientAccount.getMinBalance(payoutPeriod);
      break;
    default:
    case PayoutType::CurrentBalance:
      balance = clientAccount.getCurrentBalance();
      break;
  }
  Money payoutAmount = balance * rateForPeriod(rate, payoutPeriod);
  shortage = bankRound(payoutAmount - bankAccount.getAvailableBalance());
  if (payoutAmount < 0) {
    return TransactionResult::OK;
  }
  return bankAccount.transfer(dateTime, clientAccount, payoutAmount, transactionLog);
}

TransactionResult Credit::charge(DateTime dateTime, Account &clientAccount, Account &bankAccount, TransactionLog &transactionLog) {
  Money chargeAmount = (amount - clientAccount.getCurrentBalance()) * rateForPeriod(rate, chargePeriod);
  if (chargeAmount < 0) {
    return TransactionResult::OK;
  }
  return clientAccount.transfer(dateTime, bankAccount, chargeAmount, transactionLog);
}

bool Client::isa(Client::GeneralType genType) {
  switch (type) {
    case Type::Individual:
      return genType == GeneralType::Individual;
    case Type::LegalEntity:
      return genType == GeneralType::LegalEntity;
    case Type::VIPIndividual:
      return genType == GeneralType::Individual;
    case Type::VIPLegalEntity:
      return genType == GeneralType::LegalEntity;
    default:
      return false;
  }
}

Integer &Client::getNumAccounts(Currency currency) {
  switch (currency) {
    default:
    case Currency::RUB:
      return numAccounts.rub;
    case Currency::YUAN:
      return numAccounts.yuan;
    case Currency::USD:
      return numAccounts.usd;
    case Currency::EUR:
      return numAccounts.eur;
  }
}

Client::GeneralType Client::toGeneral(Client::Type type) {
  switch (type) {
    case Client::Type::Individual:
      return Client::GeneralType::Individual;
    case Client::Type::LegalEntity:
      return Client::GeneralType::LegalEntity;
    case Client::Type::VIPIndividual:
      return Client::GeneralType::Individual;
    case Client::Type::VIPLegalEntity:
      return Client::GeneralType::LegalEntity;
    default:
      break;
  }
  return Client::GeneralType::Individual;
}

bool Client::isVIP(Client::Type type) {
  switch (type) {
    case Client::Type::Individual:
    case Client::Type::LegalEntity:
      return false;
    case Client::Type::VIPIndividual:
    case Client::Type::VIPLegalEntity:
      return true;
    default:
      return false;
  }
}

}  // namespace bank
