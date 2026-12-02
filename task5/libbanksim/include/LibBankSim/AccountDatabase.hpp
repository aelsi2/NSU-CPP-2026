#ifndef __LIBBANKSIM_ACCOUNTDATABASE_HPP__
#define __LIBBANKSIM_ACCOUNTDATABASE_HPP__

#include <optional>
#include "LibBankSim/Events.hpp"
#include "LibBankSim/Model.hpp"
#include "LibBankSim/Data.hpp"

namespace bank {

enum class PeriodResult {
  OK,
  /// A client couldn't pay for their credits/loans.
  ClientDefault,
  /// The bank couldn't pay for deposits/debit cards.
  BankDefault,
};

enum class OpenResult {
  OK,
  /// Request was invalid.
  InvalidRequest,
  /// Credit card, loan or deposit amount too small.
  AmountTooSmall,
  /// The client has too many accounts.
  TooManyAccounts,
  /// Bank doesn't have enough money to give credit.
  BankInsufficientFunds,
};

enum class CloseResult {
  OK,
  /// Account closed or does not exist.
  InvalidAccount,
  /// Tried to manually close a loan or a deposit.
  MustAutoClose,
  /// Credit card balance not equal to the max balance.
  CreditInAction,
  /// Debit card/account has a negative balance.
  NegativeBalance,
};

enum class ExchangeResult {
  OK,
  /// Bank doesn't have enough money in the "to" currency to perform the exchange.
  BankInsufficientFunds,
};

enum class TopUpResult {
  OK,
  /// Account closed or does not exist.
  InvalidAccount,
  /// Overpaid when account is a loan.
  InvalidLoanAmount,
  /// Money cannot be added to the account.
  InvalidOperation,
  /// Too little money to add; fee is larger than the sum.
  CannotPayFee,
  /// Bank doesn't have enough money to exchange currency.
  BankInsufficientFunds,
};

enum class WithdrawResult {
  OK,
  /// Account closed or does not exist.
  InvalidAccount,
  /// Tried to withdraw more than available.
  InsufficientFunds,
  /// Tried to withdraw more than available.
  CannotPayFee,
  /// Money cannot be withdrawn from the account.
  InvalidOperation,
  /// Bank doesn't have enough money to exchange currency.
  BankInsufficientFunds,
};

enum class TransferResult {
  OK,
  /// Account closed or does not exist.
  InvalidAccount,
  /// Overpaid when account is a loan.
  InvalidLoanAmount,
  /// Tried to withdraw more than available.
  InsufficientFunds,
  /// Tried to withdraw more than available.
  CannotPayFee,
  /// Money cannot be withdrawn from the source account or added to the destination account.
  InvalidOperation,
  /// Bank doesn't have enough money to exchange currency.
  BankInsufficientFunds,
};

class AccountDatabase {
 public:
  AccountDatabase(TransactionLog &transactionLog) : transactionLog(transactionLog) {}

  /// Ends a bank period, charging credits and paying back deposits.
  PeriodResult beginNewPeriod(DateTime dateTime, Period period);

  /// Gets a client with the specified id and name. Returns nullptr if there is no client that matches.
  Client *getClient(const FixedString &name, Client::GeneralType type);
  Client *getClient(Integer uid);
  /// Registers a new client with the specified name and type.
  Client &registerClient(const FixedString &name, Client::Type type);

  std::size_t getNumClients();

  /// Checks if the account is owned by the client.
  std::optional<Integer> getOwner(Integer accountId);
  /// Checks if the account is owned by the client.
  bool checkOwnership(Integer clientId, Integer accountId);

  /// Gets an account by id. Returns nullptr if there is no account with the uid.
  const Account *getAccount(Integer accountId);
  
  /// Gets the balance of an account.
  bool getBalance(Integer accountId, Money &balance);

  /// Opens a new plain account for the client.
  OpenResult openAccount(DateTime dateTime, Integer clientId, const events::AccountRequest &request, Integer &outAccountId, Money &outBalance);
  /// Opens a new debit card for the client.
  OpenResult openDebitCard(DateTime dateTime, Integer clientId, const events::DebitCardRequest &request, Integer &outAccountId,
                           Money &outBalance);
  /// Opens a new credit card for the client.
  OpenResult openCreditCard(DateTime dateTime, Integer clientId, const events::CreditCardRequest &request, Integer &outAccountId,
                            Money &outBalance);
  /// Opens a new deposit for the client.
  OpenResult openDeposit(DateTime dateTime, Integer clientId, const events::DepositRequest &request, Integer &outAccountId);
  /// Opens a new loan for the client.
  OpenResult openLoan(DateTime dateTime, Integer clientId, const events::LoanRequest &request, Integer &outAccountId);

  /// Closes an account, marking it closed, and removes the associated entries in the other tables.
  CloseResult closeAccount(DateTime dateTime, Integer accountId, Money &outMoney);

  /// Adds funds to an account in the same currency.
  TopUpResult topUp(DateTime dateTime, Integer accountId, Money amount, bool takeFee, Money &outBalance);
  /// Adds funds to an account, converting from the specified currency.
  TopUpResult topUp(DateTime dateTime, Integer accountId, Money amount, Currency currency, bool takeFee,
                    Money &outBalance);
  /// Withdraws funds from an account in the same currency.
  WithdrawResult withdraw(DateTime dateTime, Integer accountId, Money amount, bool takeFee, Money &outBalance);
  /// Withdraws funds from an account, converting to the specified currency.
  WithdrawResult withdraw(DateTime dateTime, Integer accountId, Money amount, Currency currency, bool takeFee,
                          Money &outBalance);
  /// Transfers funds from one account to another, optionally taking fee.
  TransferResult transfer(DateTime dateTime, Integer from, Integer to, Money amount, bool takeFee);

  /// Converts the specified amount of currency in the reserves.
  ExchangeResult exchangeCurrency(DateTime dateTime, Money amount, Currency from, Currency to, Money &outAmount);

  // These are public for initialization purposes.
  Table<Client> clients;
  Table<Account> accounts;
  Table<Deposit> deposits;
  Table<Credit> credits;
  Table<ClientDepositInfo> clientDeposits;
  Table<ClientCreditInfo> clientCredits;
  Table<BankAccount, 100> bankAccounts;
  FixedVector<ExchangeRate, 16> exchangeRates;

 private:
  bool chargeCredits(DateTime dateTime, Period period);
  bool payoutDeposits(DateTime dateTime, Period period);
  void resetStats(Period period);

  /// Tries to borrow the specified amount of money from deposits and transfer it to the specified account.
  bool tryBorrowDeposits(DateTime dateTime, Account &to, Money amount);

  bool tryUnborrowDeposits(DateTime dateTime);

  /// Finds the bank reserves account with the specified currency.
  Account &findBankAccount(Currency currency);

  bool findExchangeRate(Currency from, Currency to, Real &rate);
  void tryAutoClose(DateTime dateTime, Account &account);

  Money getTopUpFee(Money amount);
  Money getWithdrawFee(Money amount, const Account &sourceAccount);
  Money getTransferFee(Money amount, const Account &sourceAccount);

  bool canTopUp(DateTime dateTime, Account &account);
  bool canWithdraw(DateTime dateTime, Account &account);
  
  TransactionLog &transactionLog;
};

}  // namespace bank

#endif  // __LIBBANKSIM_ACCOUNTDATABASE_HPP__
