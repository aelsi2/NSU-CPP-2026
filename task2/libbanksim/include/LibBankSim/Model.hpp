#ifndef __LIBBANKSIM_MODEL_HPP__
#define __LIBBANKSIM_MODEL_HPP__

#include <limits>

#include "LibBankSim/Data.hpp"
#include "LibBankSim/TransactionLog.hpp"

namespace bank {

enum class Currency {
  RUB,
  YUAN,
  USD,
  EUR,
};

enum class Period {
  Day = 1,
  Month = 30,
  QuarterYear = 90,
  HalfYear = 180,
  Year = 365,
};

inline Integer periodToDays(Period period) { return static_cast<Integer>(period); }

class Account {
 public:
  enum class Type {
    /// Has an associated deposit entry. Closed manually when balance is nonnegative.
    Debit,
    /// Has an associated deposit entry. Can't top up. Can't withdraw until the period expires. Closed automatically
    /// when balance is
    /// zero.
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
        maxBalanceLimit(0),
        isValid(false),
        balance(0),
        minBalance{0, 0, 0, 0, 0},
        borrowed(0),
        monthlyPayments(0) {}

  Account(Integer uid, Type type, Currency currency, Money initialBalance = 0.0,
          Money limit = std::numeric_limits<Money>::infinity())
      : uid(uid),
        type(type),
        currency(currency),
        maxBalanceLimit(bankRound(limit)),
        isValid(true),
        balance(bankRound(initialBalance)),
        minBalance{
            .day = initialBalance,
            .month = initialBalance,
            .quarterYear = initialBalance,
            .halfYear = initialBalance,
            .year = initialBalance,
        },
        borrowed(0),
        monthlyPayments(0) {}

  TransactionResult topUp(DateTime dateTime, Money amount, TransactionLog &transactionLog);
  TransactionResult withdraw(DateTime dateTime, Money amount, TransactionLog &transactionLog);
  TransactionResult transfer(DateTime dateTime, Account &to, Money amount, TransactionLog &transactionLog);

  bool borrow(DateTime dateTime, Account &to, Money &amount, TransactionLog &transactionLog);
  bool unborrow(DateTime dateTime, Account &from, Money &shortage, TransactionLog &transactionLog);

  Money getAvailableBalance() { return balance; }
  Money getCurrentBalance() const { return bankRound(balance + borrowed); }
  Money getBorrowedAmount() const { return borrowed; }

  Money getMinBalance(Period period) const;
  void resetMinBalance(Period period);
  Money getMonthlyPayments() const { return monthlyPayments; }
  void resetMonthlyPayments() { monthlyPayments = 0; }
  void addMontlyPayment(Money amount) { monthlyPayments = bankRound(monthlyPayments + amount); }

  bool getIsValid() const { return isValid; }
  void close() { isValid = false; }

  Integer uid;
  Type type;
  Currency currency;
  Money maxBalanceLimit;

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
  Money borrowed;
  Money monthlyPayments;
};

class Deposit {
 public:
  enum class PayoutType {
    MinBalance,
    CurrentBalance,
  };

  enum class ActivePeriod {
    QuarterYear = 90,
    HalfYear = 182,
    Year = 365,
    TwoYears = 730,
  };

  Deposit() : uid(0), rate(0), payoutPeriod(Period::Day), payoutType(PayoutType::MinBalance), opened(0), activeFor(0) {}

  Deposit(Integer uid, Date opened) : Deposit(uid, 0.0, Period::Day, PayoutType::MinBalance, opened) {}

  Deposit(Integer uid, Real rate, Period payoutPeriod, PayoutType payoutType, Date opened)
      : Deposit(uid, rate, payoutPeriod, payoutType, opened, std::numeric_limits<Integer>::max() - opened) {}

  Deposit(Integer uid, Real rate, Period payoutPeriod, PayoutType payoutType, Date opened, Integer activeFor)
      : uid(uid),
        rate(rate),
        payoutPeriod(payoutPeriod),
        payoutType(payoutType),
        opened(opened),
        activeFor(activeFor) {}

  TransactionResult payout(DateTime dateTime, Account &clientAccount, Account &bankAccount, Money &shortage,
                           TransactionLog &transactionLog);
  bool isActive(DateTime dateTime) { return dateTime.date <= opened + activeFor; }
  bool isExpiring(DateTime dateTime) { return dateTime.date == opened + activeFor; }

  Integer uid;
  Real rate;
  Period payoutPeriod;
  PayoutType payoutType;
  Date opened;
  Integer activeFor;
};

class Credit {
 public:
  Credit() : uid(0), rate(0), amount(0), chargePeriod(Period::Day) {}

  Credit(Integer uid, Real rate, Money amount, Period chargePeriod)
      : uid(uid), rate(rate), amount(amount), chargePeriod(chargePeriod) {}

  TransactionResult charge(DateTime dateTime, Account &clientAccount, Account &bankAccount,
                           TransactionLog &transactionLog);

  Integer uid;
  Real rate;
  Money amount;
  Period chargePeriod;
};

struct Client {
  enum class GeneralType {
    Individual,
    LegalEntity,
  };

  enum class Type {
    Individual,
    LegalEntity,
    VIPIndividual,
    VIPLegalEntity,
  };

  bool isa(Type checkType) const { return type == checkType; }
  bool isa(GeneralType genType) const;
  bool isVIP() const;

  static Client::GeneralType toGeneral(Client::Type type);
  static Client::Type fromGeneral(Client::GeneralType type);
  static bool isVIP(Client::Type type);

  Integer &getNumAccounts(Currency currency);

  Integer uid;
  FixedString name;
  Type type;
  struct {
    Integer rub = 0;
    Integer yuan = 0;
    Integer usd = 0;
    Integer eur = 0;
  } numAccounts;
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
  Integer uid;
  /// ID of the deposit entry.
  Integer depositId;
  /// ID of the client.
  Integer clientId;
};

struct ClientCreditInfo {
  /// ID of the account.
  Integer uid;
  /// ID of the credit entry.
  Integer creditId;
  /// ID of the client.
  Integer clientId;
};

struct BankAccount {
  /// ID of the account.
  Integer uid;
};

struct ExchangeRate {
  Currency from;
  Currency to;
  Real toFromRation;
};

}  // namespace bank

#endif  // __LIBBANKSIM_MODEL_HPP__
