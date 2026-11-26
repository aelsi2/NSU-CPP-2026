#ifndef __LIBBANKSIM_MODEL_HPP__
#define __LIBBANKSIM_MODEL_HPP__

#include <limits>

#include "LibBankSim/Data.hpp"

namespace bank {

enum class Currency {
  RUB,
  YUAN,
  USD,
  EUR,
};

enum class Period {
  Day,
  Month,
  QuarterYear,
  HalfYear,
  Year,
};

class Account {
 public:
  enum class Type {
    /// Has an associated deposit entry. Closed manually when balance is nonnegative.
    Debit,
    /// Has an associated deposit entry. Can't withdraw until the period expires. Closed automatically when balance is zero.
    Deposit,
    /// Has an associated credit entry. Closed manually when balance is equal to the credit amount.
    Credit,
    /// Has an associated credit entry. Closed automatically when balance is equal to the loan amount.
    Loan,
  };

  Account()
      : uid(0),
        type(Type::Debit),
        currency(Currency::RUB),
        balanceLimit(0),
        isValid(false),
        balance(0),
        minBalance{0, 0, 0, 0, 0} {}

  Account(Integer uid, Type type, Currency currency, Money initialBalance = 0.0,
          Money limit = std::numeric_limits<Money>::infinity())
      : uid(uid),
        type(type),
        currency(currency),
        balanceLimit(limit),
        isValid(true),
        balance(initialBalance),
        minBalance{
            .day = initialBalance,
            .month = initialBalance,
            .quarterYear = initialBalance,
            .halfYear = initialBalance,
            .year = initialBalance,
        } {}

  TransactionResult deposit(DateTime dateTime, Real amount);
  TransactionResult withdraw(DateTime dateTime, Real amount);
  TransactionResult transfer(DateTime dateTime, Account &to, Real amount);

  Real getCurrentBalance() const { return balance; }
  Real getMinBalance(Period period) const;
  void resetMinBalance(Period period);

  bool hasAutoClose() const { return type == Type::Loan || type == Type::Deposit; }

  const Integer uid;
  const Type type;
  const Currency currency;
  const Real balanceLimit;

 private:
  void updateMinBalance();

  bool isValid;
  Money balance;
  struct {
    Money day;
    Money month;
    Money quarterYear;
    Money halfYear;
    Money year;
  } minBalance;
};

class Deposit {
 public:
  enum class PayoutType {
    MinBalance,
    CurrentBalance,
  };

  Deposit() : uid(0), rate(0), payoutPeriod(Period::Day), payoutType(PayoutType::MinBalance), opened(0), activeFor(0) {}

  Deposit(Integer uid, Real rate, Period payoutPeriod, PayoutType payoutType, Date opened, Integer activeFor)
      : uid(uid),
        rate(rate),
        payoutPeriod(payoutPeriod),
        payoutType(payoutType),
        opened(opened),
        activeFor(activeFor) {}

  TransactionResult payout(DateTime dateTime, Account &clientAccount, Account &bankAccount);
  bool canClose(Account &account) const { return account.getCurrentBalance() >= 0; }

  const Integer uid;
  const Real rate;
  const Period payoutPeriod;
  const PayoutType payoutType;
  const Date opened;
  const Integer activeFor;
};

class Credit {
 public:
  Credit() : uid(0), rate(0), amount(0), chargePeriod(Period::Day) {}

  Credit(Integer uid, Real rate, Real amount, Period chargePeriod)
      : uid(uid), rate(rate), amount(amount), chargePeriod(chargePeriod) {}

  TransactionResult charge(DateTime dateTime, Account &clientAccount, Account &bankAccount);
  bool canClose(Account &account) const { return moneyEquals(amount, account.getCurrentBalance()); }

  const Integer uid;
  const Real rate;
  const Real amount;
  const Period chargePeriod;
};

struct Client {
  enum class Type {
    Individual,
    LegalEntity,
    VIPIndividual,
    VIPLegalEntity,
    NotClient,
  };

  const Integer uid;
  FixedString name;
  Type type;
  Integer numAcoounts;
};

struct EmployeeInfo {
  enum class Type {
    ClientManager,
    CashDesk,
    CurrencyExchange,
    VipClientManager,
  };

  Type type;
  Integer count;
};

struct ClientDepositInfo {
  /// ID of the account.
  const Integer uid;
  /// ID of the deposit entry.
  const Integer depositId;
  /// ID of the client.
  const Integer clientId;
};

struct ClientCreditInfo {
  /// ID of the account.
  const Integer uid;
  /// ID of the credit entry.
  const Integer creditId;
  /// ID of the client.
  const Integer clientId;
};

struct BankAccount {
  /// ID of the account.
  const Integer uid;
};

struct ExchangeRate {
  Currency from;
  Currency to;
  Real fromToRatio;
};

}  // namespace bank

#endif  // __LIBBANKSIM_MODEL_HPP__
