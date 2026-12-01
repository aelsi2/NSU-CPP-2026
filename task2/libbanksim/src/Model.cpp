#include "LibBankSim/Model.hpp"

#include <cassert>

#include "LibBankSim/Data.hpp"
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
  if (balance < amount) {
    return TransactionResult::FromBalanceTooLow;
  }
  balance = bankRound(balance - amount);
  updateMinBalance();
  transactionLog.printWithdraw(dateTime, uid, amount);
  return TransactionResult::OK;
}

TransactionResult Account::transfer(DateTime dateTime, Account &to, Money amount, TransactionLog &transactionLog) {
  if (balance < amount) {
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
  Money maxTotalBorrow = bankRound(getCurrentBalance() * MaxBorrowPercentage);
  if (bankRound(amount + borrowed) <= maxTotalBorrow) {
    switch (transfer(dateTime, to, amount, transactionLog)) {
      case TransactionResult::OK:
        break;
      case TransactionResult::FromBalanceTooLow:
      case TransactionResult::ToBalanceTooHigh:
        assert(false && "Could not borrow due to wrong limits");
    }
    borrowed = bankRound(borrowed + amount);
    amount = 0;
    return true;
  }
  Money maxCurrentBorrow = bankRound(maxTotalBorrow - borrowed);
  if (moneyEquals(maxCurrentBorrow, 0)) {
    return false;
  }
  switch (transfer(dateTime, to, maxCurrentBorrow, transactionLog)) {
    case TransactionResult::OK:
      break;
    case TransactionResult::FromBalanceTooLow:
    case TransactionResult::ToBalanceTooHigh:
      assert(false && "Could not borrow due to wrong limits");
  }
  borrowed = maxTotalBorrow;
  amount = bankRound(amount - maxCurrentBorrow);
  return false;
}

bool Account::unborrow(DateTime dateTime, Account &from, Money &shortage, TransactionLog &transactionLog) {
  shortage = bankRound(borrowed - from.getAvailableBalance());
  switch (from.transfer(dateTime, *this, borrowed, transactionLog)) {
    case TransactionResult::OK:
      break;
    case TransactionResult::FromBalanceTooLow:
      return false;
    case TransactionResult::ToBalanceTooHigh:
      assert(false && "Could not unborrow due to wrong limit");
  }
  borrowed = 0.0;
  return true;
}

void Account::updateMinBalance() {
  if (balance < minBalance.day) {
    minBalance.day = getCurrentBalance();
  }
  if (balance < minBalance.month) {
    minBalance.month = getCurrentBalance();
  }
  if (balance < minBalance.quarterYear) {
    minBalance.quarterYear = getCurrentBalance();
  }
  if (balance < minBalance.halfYear) {
    minBalance.halfYear = getCurrentBalance();
  }
  if (balance < minBalance.year) {
    minBalance.year = getCurrentBalance();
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
      return getCurrentBalance();
  }
}

void Account::resetMinBalance(Period period) {
  switch (period) {
    case Period::Day:
      minBalance.day = getCurrentBalance();
      break;
    case Period::Month:
      minBalance.month = getCurrentBalance();
      break;
    case Period::QuarterYear:
      minBalance.quarterYear = getCurrentBalance();
      break;
    case Period::HalfYear:
      minBalance.halfYear = getCurrentBalance();
      break;
    case Period::Year:
      minBalance.year = getCurrentBalance();
      break;
    default:
      break;
  }
}

TransactionResult Deposit::payout(DateTime dateTime, Account &clientAccount, Account &bankAccount, Money &shortage,
                                  TransactionLog &transactionLog) {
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

TransactionResult Credit::charge(DateTime dateTime, Account &clientAccount, Account &bankAccount,
                                 TransactionLog &transactionLog) {
  Money chargeAmount = (amount - clientAccount.getCurrentBalance()) * rateForPeriod(rate, chargePeriod);
  if (chargeAmount < 0) {
    return TransactionResult::OK;
  }
  return clientAccount.transfer(dateTime, bankAccount, chargeAmount, transactionLog);
}

bool Client::isa(Client::GeneralType genType) const {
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

bool Client::isVIP() const {
  switch (type) {
    case Type::Individual:
    case Type::LegalEntity:
      return false;
    case Type::VIPIndividual:
    case Type::VIPLegalEntity:
      return true;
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

Client::Type Client::fromGeneral(Client::GeneralType type) {
  switch (type) {
    case Client::GeneralType::Individual:
      return Client::Type::Individual;
    case Client::GeneralType::LegalEntity:
      return Client::Type::LegalEntity;
    default:
      break;
  }
  return Client::Type::Individual;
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
