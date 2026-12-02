#include <LibBankSim/AccountDatabase.hpp>
#include <LibBankSim/Coeffs.hpp>
#include <algorithm>
#include <cassert>

#include "LibBankSim/Data.hpp"
#include "LibBankSim/Model.hpp"

using namespace bank;

PeriodResult AccountDatabase::beginNewPeriod(DateTime dateTime, Period period) {
  if (!chargeCredits(dateTime, period)) {
    return PeriodResult::ClientDefault;
  }
  if (!payoutDeposits(dateTime, period)) {
    return PeriodResult::BankDefault;
  }
  if (!tryUnborrowDeposits(dateTime)) {
    return PeriodResult::BankDefault;
  }
  resetStats(period);
  return PeriodResult::OK;
}

bool AccountDatabase::chargeCredits(DateTime dateTime, Period period) {
  for (std::size_t index = 0; index < clientCredits.size(); index++) {
    ClientCreditInfo &clientCredit = clientCredits[index];
    Account *clientAccount = accounts.find(clientCredit.uid);
    assert(clientAccount && "Missing account for credit");
    Credit *credit = credits.find(clientCredit.creditId);
    assert(credit && "Missing credit for client credit info");

    if (!clientAccount->getIsValid() || credit->chargePeriod != period) {
      continue;
    }

    Account &bankAccount = findBankAccount(clientAccount->currency);
    switch (credit->charge(dateTime, *clientAccount, bankAccount, transactionLog)) {
      case TransactionResult::OK:
        break;
      case TransactionResult::FromBalanceTooLow:
        return false;
        break;
      case TransactionResult::ToBalanceTooHigh:
        assert(false && "Could not charge credit due to wrong limits");
    }
  }
  return true;
}

bool AccountDatabase::payoutDeposits(DateTime dateTime, Period period) {
  for (std::size_t index = 0; index < clientDeposits.size(); index++) {
    ClientDepositInfo &clientDeposit = clientDeposits[index];
    Account *clientAccount = accounts.find(clientDeposit.uid);
    assert(clientAccount && "Missing account for deposit");
    Deposit *deposit = deposits.find(clientDeposit.depositId);
    assert(deposit && "Missing deposit for client deposit info");

    if (!clientAccount->getIsValid() || deposit->payoutPeriod != period) {
      continue;
    }

    if (clientAccount->type == Account::Type::Deposit && !deposit->isActive(dateTime)) {
      continue;
    }

    Account &bankAccount = findBankAccount(clientAccount->currency);
    Money shortage = 0.0;
    while (deposit->payout(dateTime, *clientAccount, bankAccount, shortage, transactionLog) ==
           TransactionResult::FromBalanceTooLow) {
      if (!tryBorrowDeposits(dateTime, bankAccount, shortage)) {
        return false;
      }
    }
  }
  return true;
}

void AccountDatabase::resetStats(Period period) {
  for (std::size_t index = 0; index < accounts.size(); index++) {
    Account &account = accounts[index];
    account.resetMinBalance(period);
    if (period == Period::Month) {
      account.resetMonthlyPayments();
    }
  }
}

bool AccountDatabase::tryBorrowDeposits(DateTime dateTime, Account &to, Money amount) {
  for (std::size_t index = 0; index < clientDeposits.size(); index++) {
    ClientDepositInfo &clientDeposit = clientDeposits[index];
    Deposit *deposit = deposits.find(clientDeposit.depositId);
    assert(deposit && "Missing deposit for client deposit info");
    if (!deposit->isActive(dateTime) || deposit->isExpiring(dateTime)) {
      continue;
    }

    Account *account = accounts.find(clientDeposit.uid);
    assert(account && "Missing account for deposit");
    if (!account->getIsValid()) {
      continue;
    }
    if (account->type != Account::Type::Deposit) {
      continue;
    }
    if (account->currency != to.currency) {
      continue;
    }

    if (account->borrow(dateTime, to, amount, transactionLog)) {
      return true;
    }
  }
  return false;
}

bool AccountDatabase::tryUnborrowDeposits(DateTime dateTime) {
  for (std::size_t index = 0; index < clientDeposits.size(); index++) {
    ClientDepositInfo &clientDeposit = clientDeposits[index];
    Deposit *deposit = deposits.find(clientDeposit.depositId);
    assert(deposit && "Missing deposit for client deposit info");
    if (!deposit->isExpiring(dateTime)) {
      continue;
    }

    Account *account = accounts.find(clientDeposit.uid);
    assert(account && "Missing account for deposit");
    if (!account->getIsValid()) {
      continue;
    }
    if (account->type != Account::Type::Deposit) {
      continue;
    }

    Account &bankAccount = findBankAccount(account->currency);
    Money shortage = 0.0;
    while (!account->unborrow(dateTime, bankAccount, shortage, transactionLog)) {
      if (!tryBorrowDeposits(dateTime, bankAccount, shortage)) {
        return false;
      }
    }
  }
  return true;
}

Account &AccountDatabase::findBankAccount(Currency currency) {
  for (std::size_t index = 0; index < bankAccounts.size(); index++) {
    Integer uid = bankAccounts[index].uid;
    Account *account = accounts.find(uid);
    if (account && account->currency == currency) {
      return *account;
    }
  }
  assert(false && "No bank account with specified currency");
}

Client *AccountDatabase::getClient(const FixedString &name, Client::GeneralType type) {
  for (std::size_t index = 0; index < clients.size(); index++) {
    Client &client = clients[index];
    if (Client::toGeneral(client.type) != type) {
      continue;
    }
    if (client.name != name) {
      continue;
    }
    return &client;
  }
  return nullptr;
}

Client *AccountDatabase::getClient(Integer uid) {
  return clients.find(uid);
}

Client &AccountDatabase::registerClient(const FixedString &name, Client::Type type) {
  Integer uid = clients.lastId() + 1;
  Client client{
      .uid = uid,
      .name = name,
      .type = type,
      .numAccounts = {},
  };
  clients.insert(client);
  return *clients.find(uid);
}
  
std::size_t AccountDatabase::getNumClients() {
  return clients.size();
}

std::optional<Integer> AccountDatabase::getOwner(Integer accountId) {
  ClientDepositInfo *deposit = clientDeposits.find(accountId);
  if (deposit) {
    return deposit->clientId;
  }
  ClientCreditInfo *credit = clientCredits.find(accountId);
  if (credit) {
    return credit->clientId;
  }
  return std::nullopt;
}

bool AccountDatabase::checkOwnership(Integer clientId, Integer accountId) { return getOwner(accountId) == clientId; }

const Account *AccountDatabase::getAccount(Integer accountId) { return accounts.find(accountId); }

bool AccountDatabase::getBalance(Integer accountId, Money &balance) {
  Account *account = accounts.find(accountId);
  if (account) {
    balance = account->getCurrentBalance();
    return true;
  }
  return false;
}

OpenResult AccountDatabase::openAccount(DateTime dateTime, Integer clientId, const events::AccountRequest &request,
                                        Integer &outAccountId, Money &outBalance) {
  Client *client = clients.find(clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &info = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= info.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }

  Integer accountId = accounts.lastId() + 1;
  Money fee = info.accountOpenFee;

  Account account(accountId, Account::Type::Debit, request.currency, -fee);
  accounts.insert(account);
  outAccountId = accountId;

  outBalance = -fee;
  Account &bankAccount = findBankAccount(request.currency);
  bankAccount.topUp(dateTime, fee, transactionLog);

  Integer depositId = deposits.lastId() + 1;
  Deposit deposit(depositId, dateTime.date);
  deposits.insert(deposit);

  ClientDepositInfo cdi(accountId, depositId, clientId);
  clientDeposits.insert(cdi);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openDebitCard(DateTime dateTime, Integer clientId, const events::DebitCardRequest &request,
                                          Integer &outAccountId, Money &outBalance) {
  Client *client = clients.find(clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &lrInfo = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= lrInfo.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }

  Integer accountId = accounts.lastId() + 1;
  Money fee = lrInfo.accountOpenFee;

  Account account(accountId, Account::Type::Debit, request.currency, -fee);
  accounts.insert(account);
  outAccountId = accountId;

  outBalance = -fee;
  Account &bankAccount = findBankAccount(request.currency);
  bankAccount.topUp(dateTime, fee, transactionLog);

  const DebitCardInfoEntry &dcInfo = debitCardInfo(client->type, request.currency, request.payoutType);
  Integer depositId = deposits.lastId() + 1;
  Deposit deposit(depositId, dcInfo.rate, request.payoutPeriod, request.payoutType, dateTime.date);
  deposits.insert(deposit);

  ClientDepositInfo cdPair(accountId, depositId, clientId);
  clientDeposits.insert(cdPair);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openCreditCard(DateTime dateTime, Integer clientId,
                                           const events::CreditCardRequest &request, Integer &outAccountId,
                                           Money &outBalance) {
  Client *client = clients.find(clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &lrInfo = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= lrInfo.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }
  if (request.amount > lrInfo.loanLimit) {
    return OpenResult::BankInsufficientFunds;
  }

  Integer accountId = accounts.lastId() + 1;
  Money balance = bankRound(request.amount - lrInfo.accountOpenFee);
  if (balance < 0) {
    return OpenResult::AmountTooSmall;
  }

  Account account(accountId, Account::Type::Credit, request.currency, 0);
  Account &bankAccount = findBankAccount(request.currency);
  if (bankAccount.transfer(dateTime, account, balance, transactionLog) != TransactionResult::OK) {
    return OpenResult::BankInsufficientFunds;
  }

  accounts.insert(account);
  outAccountId = accountId;
  outBalance = balance;

  Integer creditId = credits.lastId() + 1;
  Credit credit(creditId, lrInfo.creditCardRate, request.amount, request.chargePeriod);
  credits.insert(credit);

  ClientCreditInfo ccPair(accountId, creditId, clientId);
  clientCredits.insert(ccPair);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openDeposit(DateTime dateTime, Integer clientId, const events::DepositRequest &request,
                                        Integer &outAccountId) {
  Client *client = clients.find(clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &lrInfo = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= lrInfo.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }
  if (bankRound(request.amount) <= 0) {
    return OpenResult::AmountTooSmall;
  }

  Integer accountId = accounts.lastId() + 1;
  Account account(accountId, Account::Type::Deposit, request.currency, 0);
  account.topUp(dateTime, request.amount, transactionLog);
  accounts.insert(account);
  outAccountId = accountId;

  const DepositInfoEntry &dcInfo = depositInfo(client->type, request.currency, request.activePeriod);
  Integer depositId = deposits.lastId() + 1;
  Deposit deposit(depositId, dcInfo.rate, request.payoutPeriod, Deposit::PayoutType::CurrentBalance, dateTime.date,
                  static_cast<Integer>(request.activePeriod));
  deposits.insert(deposit);

  ClientDepositInfo cdPair(accountId, depositId, clientId);
  clientDeposits.insert(cdPair);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openLoan(DateTime dateTime, Integer clientId, const events::LoanRequest &request,
                                     Integer &outAccountId) {
  Client *client = clients.find(clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &lrInfo = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= lrInfo.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }

  if (bankRound(request.amount) > lrInfo.loanLimit) {
    return OpenResult::BankInsufficientFunds;
  }

  Money givenAmount = bankRound(request.amount * (1 - LoanFeePercentage));
  if (givenAmount <= 0) {
    return OpenResult::AmountTooSmall;
  }

  Account &bankAccount = findBankAccount(request.currency);
  if (bankAccount.withdraw(dateTime, givenAmount, transactionLog) != TransactionResult::OK) {
    return OpenResult::BankInsufficientFunds;
  }

  Integer accountId = accounts.lastId() + 1;
  Account account(accountId, Account::Type::Loan, request.currency, 0, request.amount);
  accounts.insert(account);
  outAccountId = accountId;

  Integer creditId = credits.lastId() + 1;
  Credit credit(creditId, lrInfo.loanRate, request.amount, request.chargePeriod);
  credits.insert(credit);

  ClientCreditInfo ccPair(accountId, creditId, clientId);
  clientCredits.insert(ccPair);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

CloseResult AccountDatabase::closeAccount(DateTime dateTime, Integer accountId, Money &outMoney) {
  Account *account = accounts.find(accountId);
  if (!account || !account->getIsValid()) {
    return CloseResult::InvalidAccount;
  }

  Account &bankAccount = findBankAccount(account->currency);

  if (account->type == Account::Type::Debit) {
    ClientDepositInfo *depositInfo = clientDeposits.find(account->uid);
    assert(depositInfo && "Missing client deposit info entry");
    Client *client = clients.find(depositInfo->clientId);
    assert(client && "Missing client for deposit");

    Money fee = std::max(bankRound(CloseFeePercentage * account->getCurrentBalance()), MinCloseFee);
    if (account->transfer(dateTime, bankAccount, fee, transactionLog) != TransactionResult::OK) {
      return CloseResult::NegativeBalance;
    }

    client->getNumAccounts(account->currency) -= 1;
    outMoney = account->getCurrentBalance();
    account->close();

    return CloseResult::OK;
  } else if (account->type == Account::Type::Credit) {
    ClientCreditInfo *creditInfo = clientCredits.find(account->uid);
    assert(creditInfo && "Missing client credit info entry");
    Client *client = clients.find(creditInfo->clientId);
    assert(client && "Missing client for credit");
    Credit *credit = credits.find(creditInfo->creditId);
    assert(credit && "Missing credit for client credit info");

    if (account->transfer(dateTime, bankAccount, credit->amount, transactionLog) != TransactionResult::OK) {
      return CloseResult::CreditInAction;
    }

    client->getNumAccounts(account->currency) -= 1;
    outMoney = account->getCurrentBalance();
    account->close();

    return CloseResult::OK;
  }

  return CloseResult::MustAutoClose;
}

TopUpResult AccountDatabase::topUp(DateTime dateTime, Integer accountId, Money amount, bool takeFee,
                                   Money &outBalance) {
  Account *account = accounts.find(accountId);
  if (!account || !account->getIsValid()) {
    return TopUpResult::InvalidAccount;
  }
  return topUp(dateTime, accountId, amount, account->currency, takeFee, outBalance);
}

TopUpResult AccountDatabase::topUp(DateTime dateTime, Integer accountId, Money amount, Currency currency, bool takeFee,
                                   Money &outBalance) {
  Account *account = accounts.find(accountId);
  if (!account || !account->getIsValid()) {
    return TopUpResult::InvalidAccount;
  }
  if (!canTopUp(dateTime, *account)) {
    return TopUpResult::InvalidOperation;
  }

  Currency fromCurrency = currency;
  Currency toCurrency = account->currency;
  Account &fromAccount = findBankAccount(fromCurrency);
  Account &toAccount = findBankAccount(toCurrency);

  Real rate = 0.0;
  if (!findExchangeRate(fromCurrency, toCurrency, rate)) {
    return TopUpResult::BankInsufficientFunds;
  }
  Money toAmount = bankRound(amount * rate);
  Money fee = takeFee ? getTopUpFee(amount) : 0.0;
  Money topUpAmount = bankRound(toAmount - fee);
  if (topUpAmount < 0) {
    return TopUpResult::CannotPayFee;
  }

  switch (toAccount.transfer(dateTime, *account, topUpAmount, transactionLog)) {
    case TransactionResult::OK:
      break;
    case TransactionResult::FromBalanceTooLow:
      return TopUpResult::BankInsufficientFunds;
    case TransactionResult::ToBalanceTooHigh:
      return TopUpResult::InvalidLoanAmount;
  }
  fromAccount.topUp(dateTime, amount, transactionLog);
  outBalance = account->getCurrentBalance();
  tryAutoClose(dateTime, *account);
  return TopUpResult::OK;
}

WithdrawResult AccountDatabase::withdraw(DateTime dateTime, Integer accountId, Money amount, bool takeFee,
                                         Money &outBalance) {
  Account *account = accounts.find(accountId);
  if (!account || !account->getIsValid()) {
    return WithdrawResult::InvalidAccount;
  }
  return withdraw(dateTime, accountId, amount, account->currency, takeFee, outBalance);
}

WithdrawResult AccountDatabase::withdraw(DateTime dateTime, Integer accountId, Money amount, Currency currency,
                                         bool takeFee, Money &outBalance) {
  Account *account = accounts.find(accountId);
  if (!account || !account->getIsValid()) {
    return WithdrawResult::InvalidAccount;
  }
  if (!canWithdraw(dateTime, *account)) {
    return WithdrawResult::InvalidOperation;
  }

  Currency accCurrency = account->currency;
  Currency withdrawCurrency = currency;
  Account &accBankAccount = findBankAccount(accCurrency);
  Account &withdrawBankAccount = findBankAccount(withdrawCurrency);

  Real exchangeRate = 0.0;
  if (!findExchangeRate(accCurrency, withdrawCurrency, exchangeRate)) {
    return WithdrawResult::BankInsufficientFunds;
  }
  exchangeRate = 1 / exchangeRate;

  Money convertedAmount = bankRound(amount * exchangeRate);
  Money fee = takeFee ? getWithdrawFee(convertedAmount, *account) : 0;
  Money chargeAmount = bankRound(convertedAmount + fee);

  if (convertedAmount > account->getCurrentBalance()) {
    return WithdrawResult::InsufficientFunds;
  }
  if (account->transfer(dateTime, accBankAccount, chargeAmount, transactionLog) != TransactionResult::OK) {
    return WithdrawResult::CannotPayFee;
  }
  switch (withdrawBankAccount.withdraw(dateTime, amount, transactionLog)) {
    default:
      break;
    case TransactionResult::FromBalanceTooLow:
      accBankAccount.transfer(dateTime, *account, chargeAmount, transactionLog);
      return WithdrawResult::BankInsufficientFunds;
  }

  outBalance = account->getCurrentBalance();
  tryAutoClose(dateTime, *account);
  return WithdrawResult::OK;
}

TransferResult AccountDatabase::transfer(DateTime dateTime, Integer from, Integer to, Money amount, bool takeFee) {
  Account *fromAccount = accounts.find(from);
  Account *toAccount = accounts.find(to);
  if (!fromAccount || !fromAccount->getIsValid()) {
    return TransferResult::InvalidAccount;
  }
  if (!toAccount || !toAccount->getIsValid()) {
    return TransferResult::InvalidAccount;
  }
  if (!canWithdraw(dateTime, *fromAccount)) {
    return TransferResult::InvalidOperation;
  }
  if (!canTopUp(dateTime, *toAccount)) {
    return TransferResult::InvalidOperation;
  }

  Currency fromCurrency = fromAccount->currency;
  Currency toCurrency = toAccount->currency;
  Account &fromBankAccount = findBankAccount(fromCurrency);
  Account &toBankAccount = findBankAccount(toCurrency);

  Money fee = takeFee ? getTransferFee(amount, *fromAccount) : 0.0;
  Money chargeAmount = bankRound(amount + fee);
  Real exchangeRate = 0.0;
  if (!findExchangeRate(fromCurrency, toCurrency, exchangeRate)) {
    return TransferResult::BankInsufficientFunds;
  }
  Money topUpAmount = bankRound(amount * exchangeRate);

  if (amount > fromAccount->getCurrentBalance()) {
    return TransferResult::InsufficientFunds;
  }
  if (fromAccount->transfer(dateTime, fromBankAccount, chargeAmount, transactionLog) != TransactionResult::OK) {
    return TransferResult::CannotPayFee;
  }
  switch (toBankAccount.transfer(dateTime, *toAccount, topUpAmount, transactionLog)) {
    case TransactionResult::FromBalanceTooLow:
      fromBankAccount.transfer(dateTime, *fromAccount, chargeAmount, transactionLog);
      return TransferResult::BankInsufficientFunds;
    case TransactionResult::ToBalanceTooHigh:
      fromBankAccount.transfer(dateTime, *fromAccount, chargeAmount, transactionLog);
      return TransferResult::InvalidLoanAmount;
    default:
      break;
  }
  if (takeFee) {
    fromAccount->addMontlyPayment(amount);
  }
  tryAutoClose(dateTime, *fromAccount);
  tryAutoClose(dateTime, *toAccount);
  return TransferResult::OK;
}

ExchangeResult AccountDatabase::exchangeCurrency(DateTime dateTime, Money amount, Currency from, Currency to,
                                                 Money &outAmount) {
  Account &fromAccount = findBankAccount(from);
  Account &toAccount = findBankAccount(to);
  Real rate = 0.0;
  if (!findExchangeRate(from, to, rate)) {
    return ExchangeResult::BankInsufficientFunds;
  }
  Money toAmount = bankRound(amount * rate);
  if (toAccount.withdraw(dateTime, toAmount, transactionLog) != TransactionResult::OK) {
    return ExchangeResult::BankInsufficientFunds;
  }
  fromAccount.topUp(dateTime, amount, transactionLog);
  outAmount = toAmount;
  return ExchangeResult::OK;
}

bool AccountDatabase::findExchangeRate(Currency from, Currency to, Real &rate) {
  if (from == to) {
    rate = 1.0;
    return true;
  }
  for (std::size_t index = 0; index < exchangeRates.size(); index++) {
    const ExchangeRate &entry = exchangeRates[index];
    if (entry.from == from && entry.to == to) {
      rate = entry.toFromRation;
      return true;
    }
  }
  return false;
}

void AccountDatabase::tryAutoClose(DateTime dateTime, Account &account) {
  if (!account.getIsValid()) {
    return;
  }
  Client *client = nullptr;
  switch (account.type) {
    case Account::Type::Debit:
    case Account::Type::Credit:
      return;
    case Account::Type::Deposit: {
      if (account.getCurrentBalance() != 0) {
        return;
      }
      ClientDepositInfo *depositInfo = clientDeposits.find(account.uid);
      assert(depositInfo && "Missing client deposit info entry");
      client = clients.find(depositInfo->clientId);
    } break;
    case Account::Type::Loan: {
      ClientCreditInfo *creditInfo = clientCredits.find(account.uid);
      assert(creditInfo && "Missing client credit info entry");
      client = clients.find(creditInfo->clientId);
      Credit *credit = credits.find(creditInfo->creditId);
      assert(credit && "Missing credit for client credit info");

      if (!moneyEquals(account.getCurrentBalance(), credit->amount)) {
        return;
      }

      Account &bankAccount = findBankAccount(account.currency);
      if (account.transfer(dateTime, bankAccount, credit->amount, transactionLog) != TransactionResult::OK) {
        return;
      }
    } break;
  }
  assert(client && "Missing client for account");
  client->getNumAccounts(account.currency) -= 1;
  account.close();
}

Money AccountDatabase::getTopUpFee(Money amount) {
  return std::max(bankRound(TopUpFeePercentage * amount), MinTopUpFee);
}

Money AccountDatabase::getTransferFee(Money amount, const Account &sourceAccount) {
  Client *client = nullptr;
  switch (sourceAccount.type) {
    case Account::Type::Debit:
    case Account::Type::Deposit: {
      ClientDepositInfo *depositInfo = clientDeposits.find(sourceAccount.uid);
      assert(depositInfo && "Missing client deposit info entry");
      client = clients.find(depositInfo->clientId);
    } break;
    case Account::Type::Credit:
    case Account::Type::Loan: {
      ClientCreditInfo *creditInfo = clientCredits.find(sourceAccount.uid);
      assert(creditInfo && "Missing client credit info entry");
      client = clients.find(creditInfo->clientId);
    } break;
  }
  assert(client && "Missing account owner");
  switch (client->type) {
    case Client::Type::VIPIndividual:
    case Client::Type::VIPLegalEntity:
      return 0.0;
    default:
      break;
  }
  Money remainingFree =
      std::max(0.0, maxFreeMonthlyPayments(sourceAccount.currency) - sourceAccount.getMonthlyPayments());
  if (amount <= remainingFree) {
    return 0.0;
  }
  Money nonFree = bankRound(amount - remainingFree);
  return bankRound(nonFree * TransferFeePercentage);
}

Money AccountDatabase::getWithdrawFee(Money amount, const Account &sourceAccount) {
  switch (sourceAccount.type) {
    case Account::Type::Deposit:
      return 0.0;
    case Account::Type::Debit:
    case Account::Type::Credit:
    case Account::Type::Loan:
      break;
  }
  return std::max(bankRound(WithdrawFeePercentage * amount), MinWithdrawFee);
}

bool AccountDatabase::canTopUp(DateTime, Account &account) {
  switch (account.type) {
    case Account::Type::Debit:
      return true;
    case Account::Type::Deposit:
      return false;
    case Account::Type::Credit:
    case Account::Type::Loan:
      return true;
    default:
      return false;
  }
}

bool AccountDatabase::canWithdraw(DateTime dateTime, Account &account) {
  switch (account.type) {
    case Account::Type::Debit:
      return true;
    case Account::Type::Deposit: {
      ClientDepositInfo *depositInfo = clientDeposits.find(account.uid);
      assert(depositInfo && "Missing client deposit info entry");
      Deposit *deposit = deposits.find(depositInfo->depositId);
      assert(deposit && "Missing deposit for client deposit info");
      return !deposit->isActive(dateTime);
    }
    case Account::Type::Credit:
      return true;
    default:
      return false;
  }
}
