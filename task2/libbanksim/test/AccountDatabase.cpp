#include <gtest/gtest.h>

#include <limits>
#include <optional>

#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Data.hpp"
#include "LibBankSim/Events.hpp"
#include "LibBankSim/Model.hpp"
#include "Utils.hpp"

namespace {

using namespace bank;

class AccountDatabaseTest : public ::testing::Test {
 protected:
  TestTransactionLog transactionLog;
  AccountDatabase database{transactionLog};
  Integer clientId = 0;

  void SetUp() override {
    clientId = database.registerClient(FixedString("Test Client"), Client::Type::Individual).uid;
  }

  void addBankReserve(Integer accountId, Currency currency, Money balance) {
    database.accounts.insert(Account(accountId, Account::Type::Debit, currency, balance));
    database.bankAccounts.insert(BankAccount{accountId});
  }

  void addDebitAccount(Integer accountId, Integer depositId, Money balance,
                       Integer ownerId = 0, Currency currency = Currency::RUB) {
    if (ownerId == 0) ownerId = clientId;
    database.accounts.insert(Account(accountId, Account::Type::Debit, currency, balance));
    database.deposits.insert(Deposit(depositId, 0.0, Period::Day,
                                     Deposit::PayoutType::CurrentBalance, 1));
    database.clientDeposits.insert(ClientDepositInfo{accountId, depositId, ownerId});
    database.clients.find(ownerId)->getNumAccounts(currency) += 1;
  }

  void addDepositAccount(Integer accountId, Integer depositId, Money balance,
                         Real rate = 0.09, Period payoutPeriod = Period::Day,
                         Deposit::PayoutType payoutType = Deposit::PayoutType::CurrentBalance,
                         Date opened = 1, Integer activeFor = 90,
                         Integer ownerId = 0, Currency currency = Currency::RUB) {
    if (ownerId == 0) ownerId = clientId;
    database.accounts.insert(Account(accountId, Account::Type::Deposit, currency, balance));
    database.deposits.insert(Deposit(depositId, rate, payoutPeriod, payoutType, opened, activeFor));
    database.clientDeposits.insert(ClientDepositInfo{accountId, depositId, ownerId});
    database.clients.find(ownerId)->getNumAccounts(currency) += 1;
  }

  void addCreditAccount(Integer accountId, Integer creditId, Money balance, Money principal,
                        Real rate = 0.365, Period chargePeriod = Period::Day,
                        Integer ownerId = 0, Currency currency = Currency::RUB,
                        Money balanceLimit = std::numeric_limits<Money>::infinity(),
                        Account::Type accountType = Account::Type::Credit) {
    if (ownerId == 0) ownerId = clientId;
    database.accounts.insert(Account(accountId, accountType, currency, balance, balanceLimit));
    database.credits.insert(Credit(creditId, rate, principal, chargePeriod));
    database.clientCredits.insert(ClientCreditInfo{accountId, creditId, ownerId});
    database.clients.find(ownerId)->getNumAccounts(currency) += 1;
  }
};

TEST_F(AccountDatabaseTest, RegisteredClientCanBeFoundByNameAndGeneralType) {
  Client &vip = database.registerClient(FixedString("VIP Client"), Client::Type::VIPIndividual);

  Client *found = database.getClient(FixedString("VIP Client"), Client::GeneralType::Individual);

  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->uid, vip.uid);
  EXPECT_TRUE(found->isVIP());
  EXPECT_EQ(database.getClient(FixedString("VIP Client"), Client::GeneralType::LegalEntity), nullptr);
}

TEST_F(AccountDatabaseTest, OwnerLookupSupportsDepositAndCreditAccounts) {
  addDebitAccount(100, 1000, 40.0);
  addCreditAccount(200, 2000, 10.0, 100.0);

  EXPECT_EQ(database.getOwner(100), std::optional<Integer>(clientId));
  EXPECT_EQ(database.getOwner(200), std::optional<Integer>(clientId));
  EXPECT_TRUE(database.checkOwnership(clientId, 100));
  EXPECT_FALSE(database.checkOwnership(clientId + 1, 200));
  EXPECT_FALSE(database.getOwner(999).has_value());
}

TEST_F(AccountDatabaseTest, GetBalanceReturnsFalseForUnknownAccount) {
  addDebitAccount(100, 1000, 50.25);
  Money balance = -1.0;

  EXPECT_TRUE(database.getBalance(100, balance));
  EXPECT_TRUE(moneyEquals(balance, 50.25));
  EXPECT_FALSE(database.getBalance(999, balance));
}

TEST_F(AccountDatabaseTest, OpenAccountAppliesOpeningFeeAndRegistersOwnership) {
  addBankReserve(9000, Currency::RUB, 100000.0);
  Integer accountId = 0;
  Money initialBalance = 0.0;

  const auto result = database.openAccount(DateTime::at(1, 10), clientId,
      events::AccountRequest(Currency::RUB), accountId, initialBalance);

  ASSERT_EQ(result, OpenResult::OK);
  const Account *account = database.getAccount(accountId);
  ASSERT_NE(account, nullptr);
  EXPECT_EQ(account->type, Account::Type::Debit);
  EXPECT_EQ(account->currency, Currency::RUB);
  EXPECT_TRUE(moneyEquals(initialBalance, -10000.0));
  EXPECT_EQ(database.getOwner(accountId), std::optional<Integer>(clientId));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 110000.0));
}

TEST_F(AccountDatabaseTest, OpenAccountRejectsUnknownClientAndAccountLimit) {
  addBankReserve(9000, Currency::RUB, 100000.0);
  Integer accountId = 0;
  Money balance = 0.0;

  EXPECT_EQ(database.openAccount(DateTime::at(1, 10), clientId + 100,
      events::AccountRequest(Currency::RUB), accountId, balance), OpenResult::InvalidRequest);

  for (int i = 0; i < 3; ++i) {
    ASSERT_EQ(database.openAccount(DateTime::at(1, 10 + i), clientId,
        events::AccountRequest(Currency::RUB), accountId, balance), OpenResult::OK);
  }
  EXPECT_EQ(database.openAccount(DateTime::at(1, 14), clientId,
      events::AccountRequest(Currency::RUB), accountId, balance), OpenResult::TooManyAccounts);
}

TEST_F(AccountDatabaseTest, OpenDebitCardUsesConfiguredPayoutRateAndOpeningFee) {
  addBankReserve(9000, Currency::RUB, 0.0);
  Integer accountId = 0;
  Money initialBalance = 0.0;

  const auto result = database.openDebitCard(DateTime::at(1, 10), clientId,
      events::DebitCardRequest(Currency::RUB, Deposit::PayoutType::MinBalance, Period::Month),
      accountId, initialBalance);

  ASSERT_EQ(result, OpenResult::OK);
  EXPECT_EQ(database.getAccount(accountId)->type, Account::Type::Debit);
  EXPECT_TRUE(moneyEquals(initialBalance, -10000.0));
  ASSERT_EQ(database.deposits.size(), 1u);
  EXPECT_TRUE(moneyEquals(database.deposits[0].rate, 0.045));
  EXPECT_EQ(database.deposits[0].payoutType, Deposit::PayoutType::MinBalance);
  EXPECT_EQ(database.deposits[0].payoutPeriod, Period::Month);
}

TEST_F(AccountDatabaseTest, OpenCreditCardTransfersAvailableCreditToCardAccount) {
  addBankReserve(9000, Currency::RUB, 100000.0);
  Integer accountId = 0;
  Money cardBalance = 0.0;

  const auto result = database.openCreditCard(DateTime::at(1, 10), clientId,
      events::CreditCardRequest(50000.0, Currency::RUB, Period::Month), accountId, cardBalance);

  ASSERT_EQ(result, OpenResult::OK);
  EXPECT_EQ(database.getAccount(accountId)->type, Account::Type::Credit);
  EXPECT_TRUE(moneyEquals(cardBalance, 40000.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 60000.0));
  EXPECT_EQ(database.getOwner(accountId), std::optional<Integer>(clientId));
  ASSERT_EQ(database.credits.size(), 1u);
  EXPECT_TRUE(moneyEquals(database.credits[0].amount, 50000.0));
}

TEST_F(AccountDatabaseTest, OpenCreditCardRejectsSmallAmountAndInsufficientReserves) {
  addBankReserve(9000, Currency::RUB, 5000.0);
  Integer accountId = 0;
  Money cardBalance = 0.0;

  EXPECT_EQ(database.openCreditCard(DateTime::at(1, 10), clientId,
      events::CreditCardRequest(9999.0, Currency::RUB, Period::Month), accountId, cardBalance),
      OpenResult::AmountTooSmall);
  EXPECT_EQ(database.openCreditCard(DateTime::at(1, 10), clientId,
      events::CreditCardRequest(20000.0, Currency::RUB, Period::Month), accountId, cardBalance),
      OpenResult::BankInsufficientFunds);
  EXPECT_EQ(database.accounts.size(), 1u);
}

TEST_F(AccountDatabaseTest, OpenDepositUsesClientCurrencyAndActiveTermCoefficients) {
  Integer accountId = 0;

  const auto result = database.openDeposit(DateTime::at(5, 10), clientId,
      events::DepositRequest(25000.0, Currency::RUB, Deposit::ActivePeriod::Year, Period::Day), accountId);

  ASSERT_EQ(result, OpenResult::OK);
  const Account *account = database.getAccount(accountId);
  ASSERT_NE(account, nullptr);
  EXPECT_EQ(account->type, Account::Type::Deposit);
  EXPECT_TRUE(moneyEquals(account->getCurrentBalance(), 25000.0));
  ASSERT_EQ(database.deposits.size(), 1u);
  EXPECT_TRUE(moneyEquals(database.deposits[0].rate, 0.115));
  EXPECT_EQ(database.deposits[0].activeFor, 365u);
  EXPECT_EQ(database.getOwner(accountId), std::optional<Integer>(clientId));
}

TEST_F(AccountDatabaseTest, OpenDepositRejectsZeroOrNegativeAmount) {
  Integer accountId = 0;

  EXPECT_EQ(database.openDeposit(DateTime::at(1, 10), clientId,
      events::DepositRequest(0.0, Currency::RUB, Deposit::ActivePeriod::QuarterYear, Period::Day), accountId),
      OpenResult::AmountTooSmall);
  EXPECT_EQ(database.openDeposit(DateTime::at(1, 10), clientId,
      events::DepositRequest(-10.0, Currency::RUB, Deposit::ActivePeriod::QuarterYear, Period::Day), accountId),
      OpenResult::AmountTooSmall);
  EXPECT_EQ(database.accounts.size(), 0u);
}

TEST_F(AccountDatabaseTest, OpenLoanCreatesLoanAccountAndDeductsOriginationFee) {
  addBankReserve(9000, Currency::RUB, 500000.0);
  Integer accountId = 0;

  const auto result = database.openLoan(DateTime::at(1, 10), clientId,
      events::LoanRequest(100000.0, Currency::RUB, Period::Month), accountId);

  ASSERT_EQ(result, OpenResult::OK);
  const Account *account = database.getAccount(accountId);
  ASSERT_NE(account, nullptr);
  EXPECT_EQ(account->type, Account::Type::Loan);
  EXPECT_TRUE(moneyEquals(account->getCurrentBalance(), 0.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 400100.0));
  ASSERT_EQ(database.credits.size(), 1u);
  EXPECT_TRUE(moneyEquals(database.credits[0].amount, 100000.0));
  EXPECT_TRUE(moneyEquals(database.credits[0].rate, 0.122));
  EXPECT_EQ(database.getOwner(accountId), std::optional<Integer>(clientId));
}

TEST_F(AccountDatabaseTest, OpenLoanRejectsAmountAboveConfiguredLimitAndLowReserves) {
  addBankReserve(9000, Currency::RUB, 1000.0);
  Integer accountId = 0;

  EXPECT_EQ(database.openLoan(DateTime::at(1, 10), clientId,
      events::LoanRequest(3'000'001.0, Currency::RUB, Period::Month), accountId),
      OpenResult::BankInsufficientFunds);
  EXPECT_EQ(database.openLoan(DateTime::at(1, 10), clientId,
      events::LoanRequest(100000.0, Currency::RUB, Period::Month), accountId),
      OpenResult::BankInsufficientFunds);
  EXPECT_EQ(database.credits.size(), 0u);
}

TEST_F(AccountDatabaseTest, CloseDebitAccountChargesPercentageFeeAndInvalidatesAccount) {
  addDebitAccount(100, 1000, 2000.0);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money returned = 0.0;

  const auto result = database.closeAccount(DateTime::at(2, 10), 100, returned);

  EXPECT_EQ(result, CloseResult::OK);
  EXPECT_TRUE(moneyEquals(returned, 1970.0));
  EXPECT_FALSE(database.getAccount(100)->getIsValid());
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 30.0));
}

TEST_F(AccountDatabaseTest, CloseAccountRejectsNegativeBalanceAndUnknownAccount) {
  addDebitAccount(100, 1000, -5.0);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money returned = 0.0;

  EXPECT_EQ(database.closeAccount(DateTime::at(2, 10), 999, returned), CloseResult::InvalidAccount);
  EXPECT_EQ(database.closeAccount(DateTime::at(2, 10), 100, returned), CloseResult::NegativeBalance);
  EXPECT_TRUE(database.getAccount(100)->getIsValid());
}

TEST_F(AccountDatabaseTest, CreditCardWithOutstandingDebtCannotBeClosed) {
  addCreditAccount(100, 1000, 50.0, 100.0, 0.0, Period::Month);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money returned = 0.0;

  EXPECT_EQ(database.closeAccount(DateTime::at(2, 10), 100, returned), CloseResult::CreditInAction);
  EXPECT_TRUE(database.getAccount(100)->getIsValid());
}

TEST_F(AccountDatabaseTest, FullyRepaidCreditCardCanBeClosed) {
  addCreditAccount(100, 1000, 100.0, 100.0, 0.0, Period::Month);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money returned = 0.0;

  EXPECT_EQ(database.closeAccount(DateTime::at(2, 10), 100, returned), CloseResult::OK);
  EXPECT_TRUE(moneyEquals(returned, 0.0));
  EXPECT_FALSE(database.getAccount(100)->getIsValid());
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 100.0));
}

TEST_F(AccountDatabaseTest, DepositCannotBeClosedManually) {
  addDepositAccount(100, 1000, 500.0);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money returned = 0.0;

  EXPECT_EQ(database.closeAccount(DateTime::at(2, 10), 100, returned), CloseResult::MustAutoClose);
  EXPECT_TRUE(database.getAccount(100)->getIsValid());
}

TEST_F(AccountDatabaseTest, TopUpWithoutFeeCreditsFullAmount) {
  addDebitAccount(100, 1000, 50.0);
  addBankReserve(9000, Currency::RUB, 100.0);
  Money newBalance = 0.0;

  const auto result = database.topUp(DateTime::at(1, 10), 100, 25.0, false, newBalance);

  EXPECT_EQ(result, TopUpResult::OK);
  EXPECT_TRUE(moneyEquals(newBalance, 75.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 100.0));
}

TEST_F(AccountDatabaseTest, TopUpWithFeeCreditsMinimumTariffToBankReserve) {
  addDebitAccount(100, 1000, 50.0);
  addBankReserve(9000, Currency::RUB, 100.0);
  Money newBalance = 0.0;

  const auto result = database.topUp(DateTime::at(1, 10), 100, 10.0, true, newBalance);

  EXPECT_EQ(result, TopUpResult::OK);
  EXPECT_TRUE(moneyEquals(newBalance, 59.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 101.0));
}

TEST_F(AccountDatabaseTest, TopUpRejectsDepositAndOverpaymentOfLimitedLoan) {
  addDepositAccount(100, 1000, 50.0);
  addCreditAccount(200, 2000, 90.0, 100.0, 0.0, Period::Month, clientId,
                   Currency::RUB, 100.0, Account::Type::Loan);
  addBankReserve(9000, Currency::RUB, 1000.0);
  Money newBalance = 0.0;

  EXPECT_EQ(database.topUp(DateTime::at(2, 10), 100, 10.0, false, newBalance), TopUpResult::InvalidOperation);
  EXPECT_EQ(database.topUp(DateTime::at(2, 10), 200, 20.0, false, newBalance), TopUpResult::InvalidLoanAmount);
  EXPECT_TRUE(moneyEquals(database.getAccount(200)->getCurrentBalance(), 90.0));
}

TEST_F(AccountDatabaseTest, TopUpConvertsForeignCurrencyUsingExchangeRate) {
  addDebitAccount(100, 1000, 10.0, clientId, Currency::RUB);
  addBankReserve(9000, Currency::RUB, 1000.0);
  addBankReserve(9001, Currency::USD, 0.0);
  database.exchangeRates.push_back(ExchangeRate{Currency::USD, Currency::RUB, 90.0});
  Money newBalance = 0.0;

  const auto result = database.topUp(DateTime::at(1, 10), 100, 2.0, Currency::USD, false, newBalance);

  EXPECT_EQ(result, TopUpResult::OK);
  EXPECT_TRUE(moneyEquals(newBalance, 190.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9001)->getCurrentBalance(), 2.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 820.0));
}

TEST_F(AccountDatabaseTest, WithdrawWithoutFeeDebitsRequestedAmount) {
  addDebitAccount(100, 1000, 80.0);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money newBalance = 0.0;

  const auto result = database.withdraw(DateTime::at(1, 10), 100, 30.0, false, newBalance);

  EXPECT_EQ(result, WithdrawResult::OK);
  EXPECT_TRUE(moneyEquals(newBalance, 50.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 0.0));
}

TEST_F(AccountDatabaseTest, WithdrawWithFeeCreditsMinimumTariffToBankReserve) {
  addDebitAccount(100, 1000, 100.0);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money newBalance = 0.0;

  const auto result = database.withdraw(DateTime::at(1, 10), 100, 10.0, true, newBalance);

  EXPECT_EQ(result, WithdrawResult::OK);
  EXPECT_TRUE(moneyEquals(newBalance, 87.5));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 2.5));
}

TEST_F(AccountDatabaseTest, WithdrawRejectsInsufficientFundsAndActiveDeposit) {
  addDebitAccount(100, 1000, 20.0);
  addDepositAccount(200, 2000, 100.0, 0.09, Period::Day,
                    Deposit::PayoutType::CurrentBalance, 1, 90);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money newBalance = 0.0;

  EXPECT_EQ(database.withdraw(DateTime::at(2, 10), 100, 20.01, false, newBalance), WithdrawResult::InsufficientFunds);
  EXPECT_EQ(database.withdraw(DateTime::at(2, 10), 200, 10.0, false, newBalance), WithdrawResult::InvalidOperation);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 20.0));
  EXPECT_TRUE(moneyEquals(database.getAccount(200)->getCurrentBalance(), 100.0));
}

TEST_F(AccountDatabaseTest, WithdrawRejectsAmountThatCannotCoverItsFee) {
  addDebitAccount(100, 1000, 10.0);
  addBankReserve(9000, Currency::RUB, 0.0);
  Money newBalance = 0.0;

  EXPECT_EQ(database.withdraw(DateTime::at(1, 10), 100, 10.0, true, newBalance), WithdrawResult::CannotPayFee);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 10.0));
}

TEST_F(AccountDatabaseTest, TransferMovesMoneyBetweenAccountsOfSameCurrency) {
  addDebitAccount(100, 1000, 100.0);
  addDebitAccount(200, 2000, 25.0);
  addBankReserve(9000, Currency::RUB, 0.0);

  const auto result = database.transfer(DateTime::at(1, 10), 100, 200, 40.0, false);

  EXPECT_EQ(result, TransferResult::OK);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 60.0));
  EXPECT_TRUE(moneyEquals(database.getAccount(200)->getCurrentBalance(), 65.0));
}

TEST_F(AccountDatabaseTest, TransferChargesOnePercentAfterMonthlyFreeAllowance) {
  addDebitAccount(100, 1000, 2000.0);
  addDebitAccount(200, 2000, 0.0);
  addBankReserve(9000, Currency::RUB, 0.0);
  database.accounts.find(100)->addMontlyPayment(100000.0);

  const auto result = database.transfer(DateTime::at(1, 10), 100, 200, 1000.0, true);

  EXPECT_EQ(result, TransferResult::OK);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 990.0));
  EXPECT_TRUE(moneyEquals(database.getAccount(200)->getCurrentBalance(), 1000.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 10.0));
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getMonthlyPayments(), 101000.0));
}

TEST_F(AccountDatabaseTest, TransferConvertsBetweenDifferentAccountCurrencies) {
  addDebitAccount(100, 1000, 100.0, clientId, Currency::USD);
  addDebitAccount(200, 2000, 5.0, clientId, Currency::EUR);
  addBankReserve(9000, Currency::USD, 0.0);
  addBankReserve(9001, Currency::EUR, 100.0);
  database.exchangeRates.push_back(ExchangeRate{Currency::USD, Currency::EUR, 0.9});

  const auto result = database.transfer(DateTime::at(1, 10), 100, 200, 10.0, false);

  EXPECT_EQ(result, TransferResult::OK);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 90.0));
  EXPECT_TRUE(moneyEquals(database.getAccount(200)->getCurrentBalance(), 14.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 10.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9001)->getCurrentBalance(), 91.0));
}

TEST_F(AccountDatabaseTest, TransferRejectsUnknownAccountAndInsufficientFunds) {
  addDebitAccount(100, 1000, 10.0);
  addDebitAccount(200, 2000, 5.0);
  addBankReserve(9000, Currency::RUB, 0.0);

  EXPECT_EQ(database.transfer(DateTime::at(1, 10), 100, 999, 1.0, false), TransferResult::InvalidAccount);
  EXPECT_EQ(database.transfer(DateTime::at(1, 10), 100, 200, 20.0, false), TransferResult::InsufficientFunds);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 10.0));
  EXPECT_TRUE(moneyEquals(database.getAccount(200)->getCurrentBalance(), 5.0));
}

TEST_F(AccountDatabaseTest, ExchangeCurrencyUsesConfiguredRateAndUpdatesReserves) {
  addBankReserve(9000, Currency::USD, 1000.0);
  addBankReserve(9001, Currency::EUR, 500.0);
  database.exchangeRates.push_back(ExchangeRate{Currency::USD, Currency::EUR, 0.9});
  Money bought = 0.0;

  const auto result = database.exchangeCurrency(DateTime::at(1, 10), 100.0, Currency::USD, Currency::EUR, bought);

  EXPECT_EQ(result, ExchangeResult::OK);
  EXPECT_TRUE(moneyEquals(bought, 90.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 1100.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9001)->getCurrentBalance(), 410.0));
}

TEST_F(AccountDatabaseTest, ExchangeCurrencyFailsWithoutRateOrDestinationReserves) {
  addBankReserve(9000, Currency::USD, 1000.0);
  addBankReserve(9001, Currency::EUR, 1.0);
  addBankReserve(9002, Currency::YUAN, 1000.0);
  database.exchangeRates.push_back(ExchangeRate{Currency::USD, Currency::EUR, 0.9});
  Money bought = 0.0;

  EXPECT_EQ(database.exchangeCurrency(DateTime::at(1, 10), 100.0, Currency::USD, Currency::EUR, bought),
            ExchangeResult::BankInsufficientFunds);
  EXPECT_EQ(database.exchangeCurrency(DateTime::at(1, 10), 10.0, Currency::USD, Currency::YUAN, bought),
            ExchangeResult::BankInsufficientFunds);
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 1000.0));
}

TEST_F(AccountDatabaseTest, BeginNewDayPaysDailyDepositInterest) {
  addBankReserve(9000, Currency::RUB, 1000.0);
  Integer accountId = 0;
  ASSERT_EQ(database.openDeposit(DateTime::at(1, 10), clientId,
      events::DepositRequest(1000.0, Currency::RUB, Deposit::ActivePeriod::Year, Period::Day), accountId),
      OpenResult::OK);

  const auto result = database.beginNewPeriod(DateTime::at(2, 10), Period::Day);

  EXPECT_EQ(result, PeriodResult::OK);
  EXPECT_NEAR(database.getAccount(accountId)->getCurrentBalance(), 1000.315, 0.001);
  EXPECT_NEAR(database.accounts.find(9000)->getCurrentBalance(), 999.685, 0.001);
}

TEST_F(AccountDatabaseTest, BeginNewPeriodReportsClientDefaultWhenCreditChargeCannotBePaid) {
  addCreditAccount(100, 1000, 0.0, 1000.0, 0.365, Period::Day);
  addBankReserve(9000, Currency::RUB, 0.0);

  EXPECT_EQ(database.beginNewPeriod(DateTime::at(2, 10), Period::Day), PeriodResult::ClientDefault);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 0.0));
}

TEST_F(AccountDatabaseTest, BeginNewPeriodChargesAffordableCredit) {
  addCreditAccount(100, 1000, 1000.0, 2000.0, 0.365, Period::Day);
  addBankReserve(9000, Currency::RUB, 0.0);

  const auto result = database.beginNewPeriod(DateTime::at(2, 10), Period::Day);

  EXPECT_EQ(result, PeriodResult::OK);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 999.0));
  EXPECT_TRUE(moneyEquals(database.accounts.find(9000)->getCurrentBalance(), 1.0));
}

TEST_F(AccountDatabaseTest, BeginNewPeriodReportsBankDefaultWhenDepositPayoutCannotBeFunded) {
  addDebitAccount(100, 100, 1000.0);
  database.deposits.find(100)->rate = 0.365;
  database.deposits.find(100)->payoutPeriod = Period::Day;
  database.deposits.find(100)->payoutType = Deposit::PayoutType::CurrentBalance;
  database.deposits.find(100)->opened = 1;
  database.deposits.find(100)->activeFor = 90;
  addBankReserve(9000, Currency::RUB, 0.0);

  EXPECT_EQ(database.beginNewPeriod(DateTime::at(2, 10), Period::Day), PeriodResult::BankDefault);
  EXPECT_TRUE(moneyEquals(database.getAccount(100)->getCurrentBalance(), 1000.0));
}

}  // namespace
