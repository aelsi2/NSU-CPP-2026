#include "LibBankSim/Model.hpp"

#include <gtest/gtest.h>

#include "LibBankSim/Data.hpp"
#include "Utils.hpp"

using namespace bank;

namespace {
constexpr DateTime TestDateTime{42, Time{10, 30}};
}

TEST(ModelAccount, DefaultZeroed) {
  Account account;

  EXPECT_FALSE(account.getIsValid());
  EXPECT_EQ(account.uid, 0);
  EXPECT_DOUBLE_EQ(account.getCurrentBalance(), 0.0);
  EXPECT_DOUBLE_EQ(account.getAvailableBalance(), 0.0);
  EXPECT_DOUBLE_EQ(account.getBorrowedAmount(), 0.0);
}

TEST(ModelAccount, TopUpNormal) {
  TestTransactionLog log;
  Account account(1, Account::Type::Debit, Currency::RUB, 10.0);

  const auto result = account.topUp(TestDateTime, 0.1236, log);

  EXPECT_EQ(result, TransactionResult::OK);
  EXPECT_NEAR(account.getCurrentBalance(), 10.124, 0.001);
  EXPECT_EQ(log.depositCalls, 1);
  EXPECT_EQ(log.lastAccountId, 1);
  EXPECT_DOUBLE_EQ(log.lastAmount, 0.1236);
  EXPECT_EQ(log.lastDateTime, TestDateTime);
}

TEST(ModelAccount, TopUpBalanceLimit) {
  TestTransactionLog log;
  Account account(1, Account::Type::Debit, Currency::RUB, 9.0, 10.0);

  const auto result = account.topUp(TestDateTime, 1.001, log);

  EXPECT_EQ(result, TransactionResult::ToBalanceTooHigh);
  EXPECT_DOUBLE_EQ(account.getCurrentBalance(), 9.0);
  EXPECT_EQ(log.depositCalls, 0);
}

TEST(ModelAccount, WithdrawNormal) {
  TestTransactionLog log;
  Account account(7, Account::Type::Debit, Currency::USD, 100.0);

  const auto result = account.withdraw(TestDateTime, 30.0, log);

  EXPECT_EQ(result, TransactionResult::OK);
  EXPECT_DOUBLE_EQ(account.getCurrentBalance(), 70.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::Day), 70.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::Month), 70.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::QuarterYear), 70.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::HalfYear), 70.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::Year), 70.0);
  EXPECT_EQ(log.withdrawCalls, 1);
  EXPECT_EQ(log.lastAccountId, 7);
  EXPECT_DOUBLE_EQ(log.lastAmount, 30.0);
}

TEST(ModelAccount, WithdrawInsufficientFunds) {
  TestTransactionLog log;
  Account account(2, Account::Type::Debit, Currency::EUR, 10.0);

  const auto result = account.withdraw(TestDateTime, 10.001, log);

  EXPECT_EQ(result, TransactionResult::FromBalanceTooLow);
  EXPECT_DOUBLE_EQ(account.getCurrentBalance(), 10.0);
  EXPECT_EQ(log.withdrawCalls, 0);
}

TEST(ModelAccount, TransferNormal) {
  TestTransactionLog log;
  Account from(1, Account::Type::Debit, Currency::RUB, 50.0);
  Account to(2, Account::Type::Debit, Currency::RUB, 10.0);

  const auto result = from.transfer(TestDateTime, to, 12.345, log);

  EXPECT_EQ(result, TransactionResult::OK);
  EXPECT_DOUBLE_EQ(from.getCurrentBalance(), 37.655);
  EXPECT_DOUBLE_EQ(to.getCurrentBalance(), 22.345);
  EXPECT_EQ(log.transferCalls, 1);
  EXPECT_EQ(log.lastFromId, 1);
  EXPECT_EQ(log.lastToId, 2);
  EXPECT_DOUBLE_EQ(log.lastAmount, 12.345);
}

TEST(ModelAccount, TransferInsufficientFunds) {
  TestTransactionLog log;
  Account from(1, Account::Type::Debit, Currency::RUB, 5.0);
  Account to(2, Account::Type::Debit, Currency::RUB, 2.0);

  const auto result = from.transfer(TestDateTime, to, 6.0, log);

  EXPECT_EQ(result, TransactionResult::FromBalanceTooLow);
  EXPECT_DOUBLE_EQ(from.getCurrentBalance(), 5.0);
  EXPECT_DOUBLE_EQ(to.getCurrentBalance(), 2.0);
  EXPECT_EQ(log.transferCalls, 0);
}

TEST(ModelAccount, TransferBalanceLimit) {
  TestTransactionLog log;
  Account from(1, Account::Type::Debit, Currency::RUB, 50.0);
  Account to(2, Account::Type::Debit, Currency::RUB, 9.0, 10.0);

  const auto result = from.transfer(TestDateTime, to, 2.0, log);

  EXPECT_EQ(result, TransactionResult::ToBalanceTooHigh);
  EXPECT_DOUBLE_EQ(from.getCurrentBalance(), 50.0);
  EXPECT_DOUBLE_EQ(to.getCurrentBalance(), 9.0);
  EXPECT_EQ(log.transferCalls, 0);
}

TEST(ModelAccount, BorrowCapped) {
  TestTransactionLog log;
  Account depositAccount(1, Account::Type::Deposit, Currency::RUB, 1000.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 0.0);
  Money requestedAmount = 900.0;

  const bool fullyBorrowed = depositAccount.borrow(TestDateTime, bankAccount, requestedAmount, log);

  EXPECT_FALSE(fullyBorrowed);
  EXPECT_DOUBLE_EQ(requestedAmount, 100.0);
  EXPECT_DOUBLE_EQ(depositAccount.getBorrowedAmount(), 800.0);
  EXPECT_DOUBLE_EQ(depositAccount.getAvailableBalance(), 200.0);
  EXPECT_DOUBLE_EQ(depositAccount.getCurrentBalance(), 1000.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 800.0);
  EXPECT_EQ(log.transferCalls, 1);
}

TEST(ModelAccount, BorrowCappedRejectsMore) {
  TestTransactionLog log;
  Account depositAccount(1, Account::Type::Deposit, Currency::RUB, 1000.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 0.0);
  Money firstRequest = 800.0;
  Money secondRequest = 1.0;

  ASSERT_TRUE(depositAccount.borrow(TestDateTime, bankAccount, firstRequest, log));
  const bool secondRequestCompleted = depositAccount.borrow(TestDateTime, bankAccount, secondRequest, log);

  EXPECT_FALSE(secondRequestCompleted);
  EXPECT_DOUBLE_EQ(firstRequest, 0.0);
  EXPECT_DOUBLE_EQ(secondRequest, 1.0);
  EXPECT_DOUBLE_EQ(depositAccount.getBorrowedAmount(), 800.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 800.0);
  EXPECT_EQ(log.transferCalls, 1);
}

TEST(ModelAccount, UnborrowFull) {
  TestTransactionLog log;
  Account depositAccount(1, Account::Type::Deposit, Currency::RUB, 1000.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 0.0);
  Money requestedAmount = 800.0;
  ASSERT_TRUE(depositAccount.borrow(TestDateTime, bankAccount, requestedAmount, log));

  Money shortage = -1.0;
  const bool returned = depositAccount.unborrow(TestDateTime, bankAccount, shortage, log);

  EXPECT_TRUE(returned);
  EXPECT_DOUBLE_EQ(shortage, 0.0);
  EXPECT_DOUBLE_EQ(depositAccount.getBorrowedAmount(), 0.0);
  EXPECT_DOUBLE_EQ(depositAccount.getAvailableBalance(), 1000.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 0.0);
  EXPECT_EQ(log.transferCalls, 2);
}

TEST(ModelAccount, UnborrowPartial) {
  TestTransactionLog log;
  Account depositAccount(1, Account::Type::Deposit, Currency::RUB, 1000.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 0.0);
  Money requestedAmount = 800.0;
  ASSERT_TRUE(depositAccount.borrow(TestDateTime, bankAccount, requestedAmount, log));
  ASSERT_EQ(bankAccount.withdraw(TestDateTime, 500.0, log), TransactionResult::OK);

  Money shortage = 0.0;
  const bool returned = depositAccount.unborrow(TestDateTime, bankAccount, shortage, log);

  EXPECT_FALSE(returned);
  EXPECT_DOUBLE_EQ(shortage, 500.0);
  EXPECT_DOUBLE_EQ(depositAccount.getBorrowedAmount(), 800.0);
  EXPECT_DOUBLE_EQ(depositAccount.getAvailableBalance(), 200.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 300.0);
}

TEST(ModelAccount, ResetMinBalance) {
  TestTransactionLog log;
  Account account(1, Account::Type::Debit, Currency::RUB, 100.0);
  ASSERT_EQ(account.withdraw(TestDateTime, 40.0, log), TransactionResult::OK);
  ASSERT_EQ(account.topUp(TestDateTime, 30.0, log), TransactionResult::OK);

  account.resetMinBalance(Period::Day);

  EXPECT_DOUBLE_EQ(account.getCurrentBalance(), 90.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::Day), 90.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::Month), 60.0);
  EXPECT_DOUBLE_EQ(account.getMinBalance(Period::QuarterYear), 60.0);
}

TEST(ModelAccount, MonthlyPayments) {
  Account account(1, Account::Type::Debit, Currency::RUB, 0.0);

  account.addMontlyPayment(10.1234);
  account.addMontlyPayment(2.0006);

  EXPECT_DOUBLE_EQ(account.getMonthlyPayments(), 12.124);
  account.resetMonthlyPayments();
  EXPECT_DOUBLE_EQ(account.getMonthlyPayments(), 0.0);
}

TEST(ModelDeposit, ActiveExpiring) {
  Deposit deposit(1, 0.1, Period::Day, Deposit::PayoutType::CurrentBalance, 10, 90);

  EXPECT_TRUE(deposit.isActive(DateTime{100, Time{8, 0}}));
  EXPECT_TRUE(deposit.isExpiring(DateTime{100, Time{8, 0}}));
  EXPECT_TRUE(deposit.isActive(DateTime{99, Time{8, 0}}));
  EXPECT_FALSE(deposit.isExpiring(DateTime{99, Time{8, 0}}));
  EXPECT_FALSE(deposit.isActive(DateTime{101, Time{8, 0}}));
}

TEST(ModelDeposit, PayoutCurrentBalance) {
  TestTransactionLog log;
  Account clientAccount(1, Account::Type::Deposit, Currency::RUB, 1000.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 1000.0);
  Deposit deposit(1, 0.12, Period::Month, Deposit::PayoutType::CurrentBalance, 1);
  Money shortage = 0.0;

  const auto result = deposit.payout(TestDateTime, clientAccount, bankAccount, shortage, log);

  EXPECT_EQ(result, TransactionResult::OK);
  EXPECT_DOUBLE_EQ(clientAccount.getCurrentBalance(), 1010.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 990.0);
  EXPECT_DOUBLE_EQ(shortage, -990.0);
  EXPECT_EQ(log.transferCalls, 1);
  EXPECT_DOUBLE_EQ(log.lastAmount, 10.0);
}

TEST(ModelDeposit, PayoutMinimumBalance) {
  TestTransactionLog log;
  Account clientAccount(1, Account::Type::Deposit, Currency::RUB, 1000.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 100.0);
  ASSERT_EQ(clientAccount.withdraw(TestDateTime, 200.0, log), TransactionResult::OK);
  ASSERT_EQ(clientAccount.topUp(TestDateTime, 200.0, log), TransactionResult::OK);
  ASSERT_DOUBLE_EQ(clientAccount.getCurrentBalance(), 1000.0);
  ASSERT_DOUBLE_EQ(clientAccount.getMinBalance(Period::Month), 800.0);

  Deposit deposit(1, 0.12, Period::Month, Deposit::PayoutType::MinBalance, 1);
  Money shortage = 0.0;
  const auto result = deposit.payout(TestDateTime, clientAccount, bankAccount, shortage, log);

  EXPECT_EQ(result, TransactionResult::OK);
  EXPECT_DOUBLE_EQ(clientAccount.getCurrentBalance(), 1008.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 92.0);
  EXPECT_DOUBLE_EQ(log.lastAmount, 8.0);
}

TEST(ModelDeposit, PayoutInsufficient) {
  TestTransactionLog log;
  Account clientAccount(1, Account::Type::Deposit, Currency::RUB, 1000.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 5.0);
  Deposit deposit(1, 0.12, Period::Month, Deposit::PayoutType::CurrentBalance, 1);
  Money shortage = 0.0;

  const auto result = deposit.payout(TestDateTime, clientAccount, bankAccount, shortage, log);

  EXPECT_EQ(result, TransactionResult::FromBalanceTooLow);
  EXPECT_DOUBLE_EQ(shortage, 5.0);
  EXPECT_DOUBLE_EQ(clientAccount.getCurrentBalance(), 1000.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 5.0);
  EXPECT_EQ(log.transferCalls, 0);
}

TEST(ModelCredit, ChargeNormal) {
  TestTransactionLog log;
  Account partiallyRepaidLoan(1, Account::Type::Loan, Currency::RUB, 500.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 0.0);
  Credit credit(1, 0.12, 1000.0, Period::Month);

  const auto chargeResult = credit.charge(TestDateTime, partiallyRepaidLoan, bankAccount, log);

  EXPECT_EQ(chargeResult, TransactionResult::OK);
  EXPECT_DOUBLE_EQ(partiallyRepaidLoan.getCurrentBalance(), 495.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 5.0);
  EXPECT_EQ(log.transferCalls, 1);
  EXPECT_DOUBLE_EQ(log.lastAmount, 5.0);
}

TEST(ModelCredit, ChargeNegative) {
  TestTransactionLog log;
  Account partiallyRepaidLoan(1, Account::Type::Loan, Currency::RUB, 500.0);
  Account bankAccount(2, Account::Type::Debit, Currency::RUB, 0.0);
  Credit credit(1, 0.12, 1000.0, Period::Month);

  credit.charge(TestDateTime, partiallyRepaidLoan, bankAccount, log);

  Account fullyRepaidLoan(3, Account::Type::Loan, Currency::RUB, 1100.0);
  const int transfersBefore = log.transferCalls;
  const auto noChargeResult = credit.charge(TestDateTime, fullyRepaidLoan, bankAccount, log);

  EXPECT_EQ(noChargeResult, TransactionResult::OK);
  EXPECT_DOUBLE_EQ(fullyRepaidLoan.getCurrentBalance(), 1100.0);
  EXPECT_DOUBLE_EQ(bankAccount.getCurrentBalance(), 5.0);
  EXPECT_EQ(log.transferCalls, transfersBefore);
}

TEST(ModelClient, HelperMethods) {
  Client individual{};
  individual.type = Client::Type::Individual;
  Client legalEntity{};
  legalEntity.type = Client::Type::LegalEntity;
  Client vipIndividual{};
  vipIndividual.type = Client::Type::VIPIndividual;
  Client vipLegalEntity{};
  vipLegalEntity.type = Client::Type::VIPLegalEntity;

  EXPECT_TRUE(individual.isa(Client::GeneralType::Individual));
  EXPECT_FALSE(individual.isa(Client::GeneralType::LegalEntity));
  EXPECT_TRUE(legalEntity.isa(Client::GeneralType::LegalEntity));
  EXPECT_FALSE(legalEntity.isVIP());
  EXPECT_TRUE(vipIndividual.isVIP());
  EXPECT_TRUE(vipIndividual.isa(Client::GeneralType::Individual));
  EXPECT_TRUE(vipLegalEntity.isVIP());
  EXPECT_TRUE(vipLegalEntity.isa(Client::GeneralType::LegalEntity));

  EXPECT_EQ(Client::toGeneral(Client::Type::VIPLegalEntity), Client::GeneralType::LegalEntity);
  EXPECT_EQ(Client::fromGeneral(Client::GeneralType::Individual), Client::Type::Individual);
  EXPECT_EQ(Client::fromGeneral(Client::GeneralType::LegalEntity), Client::Type::LegalEntity);
  EXPECT_TRUE(Client::isVIP(Client::Type::VIPIndividual));
  EXPECT_FALSE(Client::isVIP(Client::Type::LegalEntity));
}

TEST(ModelClient, CurrencyCounters) {
  Client cleint{};
  cleint.getNumAccounts(Currency::RUB) += 2;
  cleint.getNumAccounts(Currency::USD) += 1;
  cleint.getNumAccounts(Currency::EUR) += 3;
  EXPECT_EQ(cleint.numAccounts.rub, 2);
  EXPECT_EQ(cleint.numAccounts.yuan, 0);
  EXPECT_EQ(cleint.numAccounts.usd, 1);
  EXPECT_EQ(cleint.numAccounts.eur, 3);
}

TEST(BankRound, RoundHalf) {
  EXPECT_DOUBLE_EQ(bankRound(1.2345), 1.234);
  EXPECT_DOUBLE_EQ(bankRound(1.2355), 1.236);
  EXPECT_DOUBLE_EQ(bankRound(-1.2345), -1.234);
  EXPECT_DOUBLE_EQ(bankRound(-1.2355), -1.236);
}

TEST(BankRound, RoundNonHalf) {
  EXPECT_DOUBLE_EQ(bankRound(1.2344), 1.234);
  EXPECT_DOUBLE_EQ(bankRound(1.2346), 1.235);
  EXPECT_DOUBLE_EQ(bankRound(-1.2344), -1.234);
  EXPECT_DOUBLE_EQ(bankRound(-1.2346), -1.235);
}
