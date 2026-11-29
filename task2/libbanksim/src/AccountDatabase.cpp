#include <LibBankSim/AccountDatabase.hpp>
#include <LibBankSim/Coeffs.hpp>
#include <algorithm>
#include <cassert>

#include "LibBankSim/Data.hpp"
#include "LibBankSim/Model.hpp"

using namespace bank;

namespace {

constexpr Real LoanGivenPercentage = 0.999;
constexpr Real CloseFeePercentage = 0.015;
constexpr Money MinCloseFee = 10;

}  // namespace

PeriodResult AccountDatabase::beginNewPeriod(DateTime dateTime, Period period) {
  if (chargeCredits(dateTime, period, period == Period::QuarterYear) == PeriodResult::ClientDefault) {
    return PeriodResult::ClientDefault;
  }
  if (payoutDeposits(dateTime, period) == PeriodResult::BankDefault) {
    return PeriodResult::BankDefault;
  }
  resetMinima(period);
  return PeriodResult::OK;
}

PeriodResult AccountDatabase::chargeCredits(DateTime dateTime, Period period, bool allowClientDefault) {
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
    if (credit->charge(dateTime, *clientAccount, bankAccount) == TransactionResult::FromBalanceTooLow &&
        allowClientDefault) {
      return PeriodResult::ClientDefault;
    }
  }
  return PeriodResult::OK;
}

PeriodResult AccountDatabase::payoutDeposits(DateTime dateTime, Period period) {
  for (std::size_t index = 0; index < clientDeposits.size(); index++) {
    ClientDepositInfo &clientDeposit = clientDeposits[index];
    Account *clientAccount = accounts.find(clientDeposit.uid);
    assert(clientAccount && "Missing account for deposit");
    Deposit *deposit = deposits.find(clientDeposit.depositId);
    assert(deposit && "Missing deposit for client deposit info");

    if (!clientAccount->getIsValid() || deposit->payoutPeriod != period) {
      continue;
    }
    if (clientAccount->type != Account::Type::Debit && dateTime.date > deposit->opened + deposit->activeFor) {
      continue;
    }

    Account &bankAccount = findBankAccount(clientAccount->currency);
    Money shortage = 0.0;
    while (clientAccount->unborrow(dateTime, bankAccount, shortage) == TransactionResult::FromBalanceTooLow) {
      if (!tryBorrowDeposits(dateTime, period, bankAccount, shortage)) {
        return PeriodResult::BankDefault;
      }
    }

    while (deposit->payout(dateTime, *clientAccount, bankAccount, shortage) == TransactionResult::FromBalanceTooLow) {
      if (!tryBorrowDeposits(dateTime, period, bankAccount, shortage)) {
        return PeriodResult::BankDefault;
      }
    }
  }
  return PeriodResult::OK;
}

void AccountDatabase::resetMinima(Period period) {
  for (std::size_t index = 0; index < accounts.size(); index++) {
    Account &account = accounts[index];
    account.resetMinBalance(period);
  }
}

bool AccountDatabase::tryBorrowDeposits(DateTime dateTime, Period period, Account &to, Money amount) {
  if (period == Period::Year) {
    return false;
  }
  for (std::size_t index = 0; index < deposits.size(); index++) {
    Deposit &deposit = deposits[index];
    if (periodToDays(deposit.payoutPeriod) <= periodToDays(period)) {
      continue;
    }
    Account *account = accounts.find(deposit.uid);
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
    if (account->borrow(dateTime, to, amount)) {
      return true;
    }
  }
  return false;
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

bool AccountDatabase::getClientId(const FixedString &inName, Client::GeneralType inType, Integer &outClientId,
                                  Client::Type &outType) {
  for (std::size_t index = 0; index < clients.size(); index++) {
    Client &client = clients[index];
    if (Client::toGeneral(client.type) != inType) {
      continue;
    }
    if (client.name != inName) {
      continue;
    }
    outClientId = client.uid;
    outType = client.type;
    return true;
  }
  outClientId = 0;
  outType = Client::Type::Individual;
  return false;
}

Integer AccountDatabase::registerClient(const FixedString &name, Client::Type type) {
  Integer uid = clients.lastId() + 1;
  Client client{
      .uid = uid,
      .name = name,
      .type = type,
      .numAccounts = {},
  };
  clients.insert(client);
  return uid;
}

bool AccountDatabase::checkOwnership(Integer clientId, Integer accountId) {
  ClientDepositInfo *deposit = clientDeposits.find(accountId);
  if (deposit && deposit->clientId == clientId) {
    return true;
  }
  ClientCreditInfo *credit = clientCredits.find(accountId);
  if (credit && credit->clientId == clientId) {
    return true;
  }
  return false;
}

OpenResult AccountDatabase::openAccount(DateTime dateTime, const AccountRequest &request, Integer &outAccountId,
                                        Money &outBalance) {
  Client *client = clients.find(request.clientId);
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
  bankAccount.topUp(dateTime, fee);

  Integer depositId = deposits.lastId() + 1;
  Deposit deposit(depositId, dateTime.date);
  deposits.insert(deposit);

  ClientDepositInfo cdi(accountId, depositId, request.clientId);
  clientDeposits.insert(cdi);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openDebitCard(DateTime dateTime, const DebitCardRequest &request, Integer &outAccountId,
                                          Money &outBalance) {
  Client *client = clients.find(request.clientId);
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
  bankAccount.topUp(dateTime, fee);

  const DebitCardInfoEntry &dcInfo = debitCardInfo(client->type, request.currency, request.payoutType);
  Integer depositId = deposits.lastId() + 1;
  Deposit deposit(depositId, dcInfo.rate, request.payoutPeriod, request.payoutType, dateTime.date);
  deposits.insert(deposit);

  ClientDepositInfo cdPair(accountId, depositId, request.clientId);
  clientDeposits.insert(cdPair);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openCreditCard(DateTime dateTime, const CreditCardRequest &request, Integer &outAccountId,
                                           Money &outBalance) {
  Client *client = clients.find(request.clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &lrInfo = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= lrInfo.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }

  Integer accountId = accounts.lastId() + 1;
  Money balance = bankRound(request.amount - lrInfo.accountOpenFee);
  if (balance < 0) {
    return OpenResult::InvalidRequest;
  }

  Account account(accountId, Account::Type::Credit, request.currency, 0);
  Account &bankAccount = findBankAccount(request.currency);
  if (bankAccount.transfer(dateTime, account, balance) != TransactionResult::OK) {
    return OpenResult::InsufficientFunds;
  }

  accounts.insert(account);
  outAccountId = accountId;
  outBalance = balance;

  Integer creditId = credits.lastId() + 1;
  Credit credit(creditId, lrInfo.creditCardRate, request.amount, request.chargePeriod);
  credits.insert(credit);

  ClientCreditInfo ccPair(accountId, creditId, request.clientId);
  clientCredits.insert(ccPair);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openDeposit(DateTime dateTime, const DepositRequest &request, Integer &outAccountId) {
  Client *client = clients.find(request.clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &lrInfo = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= lrInfo.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }
  if (bankRound(request.amount) <= 0) {
    return OpenResult::InvalidRequest;
  }

  Integer accountId = accounts.lastId() + 1;
  Account account(accountId, Account::Type::Deposit, request.currency, 0);
  account.topUp(dateTime, request.amount);
  accounts.insert(account);
  outAccountId = accountId;

  const DepositInfoEntry &dcInfo = depositInfo(client->type, request.currency, request.activePeriod);
  Integer depositId = deposits.lastId() + 1;
  Deposit deposit(depositId, dcInfo.rate, request.payoutPeriod, request.payoutType, dateTime.date,
                  static_cast<Integer>(request.activePeriod));
  deposits.insert(deposit);

  ClientDepositInfo cdPair(accountId, depositId, request.clientId);
  clientDeposits.insert(cdPair);
  client->getNumAccounts(request.currency) += 1;

  return OpenResult::OK;
}

OpenResult AccountDatabase::openLoan(DateTime dateTime, const LoanRequest &request, Integer &outAccountId) {
  Client *client = clients.find(request.clientId);
  if (!client) {
    return OpenResult::InvalidRequest;
  }
  const LimitRateEntry &lrInfo = limitRateInfo(client->type, request.currency);
  if (client->getNumAccounts(request.currency) >= lrInfo.maxAccounts) {
    return OpenResult::TooManyAccounts;
  }

  if (bankRound(request.amount) > lrInfo.loanLimit) {
    return OpenResult::InsufficientFunds;
  }

  Money givenAmount = bankRound(request.amount * LoanGivenPercentage);
  if (givenAmount <= 0) {
    return OpenResult::InvalidRequest;
  }

  Account &bankAccount = findBankAccount(request.currency);
  if (bankAccount.withdraw(dateTime, givenAmount) != TransactionResult::OK) {
    return OpenResult::InsufficientFunds;
  }

  Integer accountId = accounts.lastId() + 1;
  Account account(accountId, Account::Type::Loan, request.currency, 0);
  accounts.insert(account);
  outAccountId = accountId;

  Integer creditId = credits.lastId() + 1;
  Credit credit(creditId, lrInfo.loanRate, request.amount, request.chargePeriod);
  credits.insert(credit);

  ClientCreditInfo ccPair(accountId, creditId, request.clientId);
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
    if (account->transfer(dateTime, bankAccount, fee) != TransactionResult::OK) {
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

    if (account->transfer(dateTime, bankAccount, credit->amount) != TransactionResult::OK) {
      return CloseResult::CreditInAction;
    }

    client->getNumAccounts(account->currency) -= 1;
    outMoney = 0;
    account->close();

    return CloseResult::OK;
  }

  return CloseResult::InvalidRequest;
}

TopUpResult AccountDatabase::topUp(DateTime dateTime, Integer accountId, Money amount, Money &outBalance) {}

TopUpResult AccountDatabase::topUp(DateTime dateTime, Integer accountId, Money amount, Currency currency,
                                   Money &outBalance) {}

WithdrawResult AccountDatabase::withdraw(DateTime dateTime, Integer accountId, Money amount, Money &outBalance) {}

WithdrawResult AccountDatabase::withdraw(DateTime dateTime, Integer accountId, Money amount, Currency currency,
                                         Money &outBalance) {}

TransferResult AccountDatabase::transfer(DateTime dateTime, Integer from, Integer to, Money amount, bool takeFee) {}
