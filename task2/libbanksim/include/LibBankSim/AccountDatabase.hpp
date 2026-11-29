#ifndef __LIBBANKSIM_ACCOUNTDATABASE_HPP__
#define __LIBBANKSIM_ACCOUNTDATABASE_HPP__

#include <LibBankSim/Model.hpp>

#include "LibBankSim/Data.hpp"
namespace bank {

struct AccountRequest {
  Integer clientId;
  Currency currency;
};

struct CreditCardRequest {
  Integer clientId;
  Money amount;
  Currency currency;
  Period chargePeriod;
};

struct DebitCardRequest {
  Integer clientId;
  Currency currency;
  Period payoutPeriod;
  Deposit::PayoutType payoutType;
};

struct LoanRequest {
  Integer clientId;
  Currency currency;
  Period chargePeriod;
  Money amount;
};

struct DepositRequest {
  Integer clientId;
  Money amount;
  Currency currency;
  Period payoutPeriod;
  Deposit::PayoutType payoutType;
  Deposit::ActivePeriod activePeriod;
};

enum class PeriodResult {
  OK,
  ClientDefault,
  BankDefault,
};

enum class OpenResult {
  OK,
  InvalidRequest,
  TooManyAccounts,
  InsufficientFunds,
};

enum class CloseResult {
  OK,
  InvalidRequest,
  InvalidAccount,
  CreditInAction,
  NegativeBalance,
};

enum class ExchangeResult {
  OK,
  InsufficientFunds,
};

enum class TopUpResult {
  OK,
  InvalidAccount,
  InvalidAmount,
  InvalidOperation,
};

enum class WithdrawResult {
  OK,
  InvalidAccount,
  InsufficientFunds,
};

enum class TransferResult {
  OK,
  InvalidAccount,
  InvalidAmount,
  InsufficientFunds,
  InvalidOperation,
};

class AccountDatabase {
 public:
  /// Ends a bank period, charging credits and paying back deposits.
  PeriodResult beginNewPeriod(DateTime dateTime, Period period);

  /// Gets client by name and type.
  /// Return value of 0 means missing, actual IDs starting from 1.
  bool getClientId(const FixedString &inName, Client::GeneralType inType, Integer &outClientId, Client::Type &outType);
  /// Registers a new client with the specified name and type.
  Integer registerClient(const FixedString &name, Client::Type type);

  /// Checks if the account is owned by the client.
  bool checkOwnership(Integer clientId, Integer accountId);

  /// Opens a new plain account for the client.
  OpenResult openAccount(DateTime dateTime, const AccountRequest &request, Integer &outAccountId, Money &outBalance);
  /// Opens a new debit card for the client.
  OpenResult openDebitCard(DateTime dateTime, const DebitCardRequest &request, Integer &outAccountId, Money &outBalance);
  /// Opens a new credit card for the client.
  OpenResult openCreditCard(DateTime dateTime, const CreditCardRequest &request, Integer &outAccountId, Money &outBalance);
  /// Opens a new deposit for the client.
  OpenResult openDeposit(DateTime dateTime, const DepositRequest &request, Integer &outAccountId);
  /// Opens a new loan for the client.
  OpenResult openLoan(DateTime dateTime, const LoanRequest &request, Integer &outAccountId);

  /// Closes an account, marking it closed, and removes the associated entries in the other tables.
  CloseResult closeAccount(DateTime dateTime, Integer accountId, Money &outMoney);

  /// Adds funds to an account in the same currency.
  TopUpResult topUp(DateTime dateTime, Integer accountId, Money amount, Money &outBalance);
  /// Adds funds to an account, converting from the specified currency.
  TopUpResult topUp(DateTime dateTime, Integer accountId, Money amount, Currency currency, Money &outBalance);
  /// Withdraws funds from an account in the same currency.
  WithdrawResult withdraw(DateTime dateTime, Integer accountId, Money amount, Money &outBalance);
  /// Withdraws funds from an account, converting to the specified currency.
  WithdrawResult withdraw(DateTime dateTime, Integer accountId, Money amount, Currency currency, Money &outBalance);
  /// Transfers funds from one account to another, optionally taking fee.
  TransferResult transfer(DateTime dateTime, Integer from, Integer to, Money amount, bool takeFee);

  /// Converts the specified amount of currency in the reserves.
  ExchangeResult exchangeCurrency(DateTime dateTime, Money amount, Currency from, Currency to, Money &outAmount);

 private:
  PeriodResult chargeCredits(DateTime dateTime, Period period, bool allowClientDefault = false);
  PeriodResult payoutDeposits(DateTime dateTime, Period period);
  void resetMinima(Period period);

  /// Tries to borrow the specified amount of money from deposits and transfer it to the specified account.
  bool tryBorrowDeposits(DateTime dateTime, Period period, Account &to, Money amount);

  /// Finds the bank reserves account with the specified currency.
  Account &findBankAccount(Currency currency);

  Table<Client> clients;
  Table<Account> accounts;
  Table<Deposit> deposits;
  Table<Credit> credits;

  Table<ClientDepositInfo> clientDeposits;
  Table<ClientCreditInfo> clientCredits;
  Table<BankAccount, 100> bankAccounts;
};

}  // namespace bank

#endif  // __LIBBANKSIM_ACCOUNTDATABASE_HPP__
