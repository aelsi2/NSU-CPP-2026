#include "LibBankSim/Reader.hpp"

#include "LibBankSim/Analytics.hpp"
#include "LibBankSim/Events.hpp"
#include "LibBankSim/Model.hpp"

using namespace bank;

namespace {

analytics::TransactionCriterion parseCriterion(const FixedString &string) {
  static const FixedString GREATER = "GREATER";
  static const FixedString LESS = "LESS";
  static const FixedString EQUAL = "EQUAL";

  if (string == GREATER) {
    return analytics::TransactionCriterion::AmountGreater;
  } else if (string == LESS) {
    return analytics::TransactionCriterion::AmountLess;
  } else if (string == EQUAL) {
    return analytics::TransactionCriterion::AmountEquals;
  }
  assert(false && "Invalid criterion");
}

Currency parseCurrency(const FixedString &string) {
  static const FixedString RUB = "RUB";
  static const FixedString YUAN = "YUAN";
  static const FixedString USD = "USD";
  static const FixedString EUR = "EUR";

  if (string == RUB) {
    return Currency::RUB;
  } else if (string == YUAN) {
    return Currency::YUAN;
  } else if (string == USD) {
    return Currency::USD;
  } else if (string == EUR) {
    return Currency::EUR;
  }
  assert(false && "Invalid currency");
}

Period parseChargePeriod(const FixedString &string) {
  static const FixedString Daily = "Charged Daily";
  static const FixedString Monthly = "Charged Monthly";
  static const FixedString Quarterly = "Charged Quarterly";
  static const FixedString SemiAnually = "Charged Semi-anually";
  static const FixedString Anually = "Charged Anually";

  if (string == Daily) {
    return Period::Day;
  } else if (string == Monthly) {
    return Period::Month;
  } else if (string == Quarterly) {
    return Period::QuarterYear;
  } else if (string == SemiAnually) {
    return Period::HalfYear;
  } else if (string == Anually) {
    return Period::Year;
  }
  assert(false && "Invalid charge period");
}

Deposit::ActivePeriod parseDepositPeriod(const FixedString &string) {
  static const FixedString QuarterYear = "3 month";
  static const FixedString HalfYear = "6 month";
  static const FixedString Year = "12 month";
  static const FixedString TwoYears = "24 month";

  if (string == QuarterYear) {
    return Deposit::ActivePeriod::QuarterYear;
  } else if (string == HalfYear) {
    return Deposit::ActivePeriod::HalfYear;
  } else if (string == Year) {
    return Deposit::ActivePeriod::Year;
  } else if (string == TwoYears) {
    return Deposit::ActivePeriod::TwoYears;
  }
  assert(false && "Invalid deposit period");
}

void parseDepositType(const FixedString &string, Period &payoutPeriod, Deposit::PayoutType &payoutType) {
  static const FixedString DailyRem = "Compounded Daily Remaining";
  static const FixedString DailyMin = "Compounded Daily Min";
  static const FixedString MonthlyRem = "Compounded Monthly";
  static const FixedString MonthlyMin = "Compounded Monthly";
  static const FixedString QuarterlyRem = "Compounded Quarterly";
  static const FixedString QuarterlyMin = "Compounded Quarterly";
  static const FixedString SemiAnuallyRem = "Compounded Semi-anually";
  static const FixedString SemiAnuallyMin = "Compounded Semi-anually";
  static const FixedString AnuallyRem = "Compounded Anually";
  static const FixedString AnuallyMin = "Compounded Anually";

  if (string == DailyRem) {
    payoutPeriod = Period::Day;
    payoutType = Deposit::PayoutType::CurrentBalance;
  } else if (string == DailyMin) {
    payoutPeriod = Period::Day;
    payoutType = Deposit::PayoutType::MinBalance;
  } else if (string == MonthlyRem) {
    payoutPeriod = Period::Month;
    payoutType = Deposit::PayoutType::CurrentBalance;
  } else if (string == MonthlyMin) {
    payoutPeriod = Period::Month;
    payoutType = Deposit::PayoutType::MinBalance;
  } else if (string == QuarterlyRem) {
    payoutPeriod = Period::QuarterYear;
    payoutType = Deposit::PayoutType::CurrentBalance;
  } else if (string == QuarterlyMin) {
    payoutPeriod = Period::QuarterYear;
    payoutType = Deposit::PayoutType::MinBalance;
  } else if (string == SemiAnuallyRem) {
    payoutPeriod = Period::HalfYear;
    payoutType = Deposit::PayoutType::CurrentBalance;
  } else if (string == SemiAnuallyMin) {
    payoutPeriod = Period::HalfYear;
    payoutType = Deposit::PayoutType::MinBalance;
  } else if (string == AnuallyRem) {
    payoutPeriod = Period::Year;
    payoutType = Deposit::PayoutType::CurrentBalance;
  } else if (string == AnuallyMin) {
    payoutPeriod = Period::Year;
    payoutType = Deposit::PayoutType::MinBalance;
  } else {
    assert(false && "Invalid deposit type");
  }
}

Client::Type parseClientType(const FixedString &string) {
  static const FixedString Individual = "Individual";
  static const FixedString LegalEntity = "Legal Entity";
  static const FixedString VipIndividual = "VIP Individual";
  static const FixedString VipLegalEntity = "VIP Legal Entity";

  if (string == Individual) {
    return Client::Type::Individual;
  } else if (string == LegalEntity) {
    return Client::Type::LegalEntity;
  } else if (string == VipIndividual) {
    return Client::Type::VIPLegalEntity;
  } else if (string == VipLegalEntity) {
    return Client::Type::VIPLegalEntity;
  }
  assert(false && "Invalid client type");
}

Client::GeneralType parseGeneralType(const FixedString &string) {
  static const FixedString Individual = "Individual";
  static const FixedString LegalEntity = "Legal Entity";

  if (string == Individual) {
    return Client::GeneralType::Individual;
  } else if (string == LegalEntity) {
    return Client::GeneralType::LegalEntity;
  }
  assert(false && "Invalid client type");
}

EmployeeInfo::Type parseEmployeeType(const FixedString &string) {
  static const FixedString ClientManager = "Client Manager";
  static const FixedString CashDesk = "Cash Desk";
  static const FixedString CurrencyExchange = "Currency Exchange";
  static const FixedString VipClientManager = "VIP Client Manager";

  if (string == ClientManager) {
    return EmployeeInfo::Type::ClientManager;
  } else if (string == CashDesk) {
    return EmployeeInfo::Type::CashDesk;
  } else if (string == CurrencyExchange) {
    return EmployeeInfo::Type::CurrencyExchange;
  } else if (string == VipClientManager) {
    return EmployeeInfo::Type::VipClientManager;
  }
  assert(false && "Invalid employee type");
}

Account::Type parseAccountType(const FixedString &string) {
  static const FixedString Debit = "debit";
  static const FixedString Deposit = "deposit";
  static const FixedString Loan = "loan";
  static const FixedString Credit = "credit";

  if (string == Debit) {
    return Account::Type::Debit;
  } else if (string == Deposit) {
    return Account::Type::Deposit;
  } else if (string == Loan) {
    return Account::Type::Loan;
  } else if (string == Credit) {
    return Account::Type::Credit;
  }
  assert(false && "Invalid account type");
}

Money makeMoney(unsigned long long intPart, unsigned int fracPart) {
  Money result = static_cast<Money>(intPart);
  if (result < 0) {
    result -= static_cast<Money>(fracPart) / 100;
  } else {
    result += static_cast<Money>(fracPart) / 100;
  }
  return result;
}

}  // namespace

#define F_DATE "%u"
#define F_TIME "%u # %u:%u"
#define F_UID "%llu"
#define F_INT "%llu"
#define F_MONEY "%llu.%03u"
#define F_STR "%s"
#define F_NAME "%99[a-zA-Z0-9/_ ]"
#define F_PER "%le"

void StdinReader::readInit() {
  readAccountsInit();
  readDepositsInit();
  readCreditsInit();
  readClientsInit();
  readClientDepositsInit();
  readBankAccountsInit();
  readClientCreditsInit();
  readEmployeesInit();
  readExchangeRatesInit();
}

void StdinReader::readAccountsInit() {
  Integer count;
  std::fscanf(stdin, "Accounts " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    Integer uid;
    FixedString accountTypeName;
    unsigned long long balanceInt;
    unsigned int balanceFrac;
    FixedString currencyName;

    std::fscanf(stdin, F_UID " # " F_NAME " # " F_MONEY " # " F_NAME "\n", &uid, accountTypeName.chars, &balanceInt,
                &balanceFrac, currencyName.chars);
    accountTypeName.trimTrailingWhitespace();
    currencyName.trimTrailingWhitespace();
    Account::Type type = parseAccountType(accountTypeName);
    Money balance = makeMoney(balanceInt, balanceFrac);
    Currency currency = parseCurrency(currencyName);

    database.accounts.insert(Account(uid, type, currency, balance));
  }
}

void StdinReader::readDepositsInit() {
  Integer count;
  std::fscanf(stdin, "Debits " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    Integer uid;
    Real payoutRate;
    FixedString depositTypeName;
    Date dateCreated;
    Integer activeFor;

    std::fscanf(stdin, F_UID " # " F_PER " # " F_NAME " # " F_DATE " # " F_INT "\n", &uid, &payoutRate,
                depositTypeName.chars, &dateCreated, &activeFor);
    depositTypeName.trimTrailingWhitespace();
    Period payoutPeriod;
    Deposit::PayoutType payoutType;
    parseDepositType(depositTypeName, payoutPeriod, payoutType);
    database.deposits.insert(Deposit(uid, payoutRate / 100, payoutPeriod, payoutType, dateCreated, activeFor));
  }
}

void StdinReader::readCreditsInit() {
  Integer count;
  std::fscanf(stdin, "Credits " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    Integer uid;
    Real chargeRate;
    unsigned long long amountInt;
    unsigned int amountFrac;
    FixedString chargePeriodName;

    std::fscanf(stdin, F_UID " # " F_PER " # " F_MONEY " # " F_NAME "\n", &uid, &chargeRate, &amountInt, &amountFrac,
                chargePeriodName.chars);
    chargePeriodName.trimTrailingWhitespace();
    Money amount = makeMoney(amountInt, amountFrac);
    Period chargePeriod = parseChargePeriod(chargePeriodName);
    database.credits.insert(Credit(uid, chargeRate / 100, amount, chargePeriod));
  }
}

void StdinReader::readClientsInit() {
  Integer count;
  std::fscanf(stdin, "Clients " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    Integer uid;
    FixedString clientName, clientTypeName;
    std::fscanf(stdin, F_UID " # " F_NAME " # " F_NAME "\n", &uid, clientName.chars, clientTypeName.chars);
    clientName.trimTrailingWhitespace();
    clientTypeName.trimTrailingWhitespace();
    Client::Type type = parseClientType(clientTypeName);
    database.clients.insert({uid, clientName, type, {}});
  }
}

void StdinReader::readClientDepositsInit() {
  Integer count;
  std::fscanf(stdin, "Client Debit " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    Integer accountId, depositId, clientId;
    std::fscanf(stdin, F_UID " # " F_UID " # " F_UID "\n", &accountId, &depositId, &clientId);
    database.clientDeposits.insert({accountId, depositId, clientId});
  }
}

void StdinReader::readBankAccountsInit() {
  Integer count;
  std::fscanf(stdin, "Bank Accounts " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    Integer uid;
    std::fscanf(stdin, F_UID "\n", &uid);
    database.bankAccounts.insert(BankAccount(uid));
  }
}

void StdinReader::readClientCreditsInit() {
  Integer count;
  std::fscanf(stdin, "Client Credit " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    Integer accountId, creditId, clientId;
    std::fscanf(stdin, F_UID " # " F_UID " # " F_UID "\n", &accountId, &creditId, &clientId);
    database.clientDeposits.insert({accountId, creditId, clientId});
  }
}

void StdinReader::readEmployeesInit() {
  Integer count;
  std::fscanf(stdin, "Work Places " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    FixedString employeeTypeName;
    Integer count;
    std::fscanf(stdin, F_NAME " # " F_INT "\n", employeeTypeName.chars, &count);
    employeeTypeName.trimTrailingWhitespace();
    EmployeeInfo::Type type = parseEmployeeType(employeeTypeName);
    bank.addEmployees({type, count});
  }
}

void StdinReader::readExchangeRatesInit() {
  Integer count;
  std::fscanf(stdin, "Exchange Rates " F_INT "\n", &count);
  for (Integer i = 0; i < count; i++) {
    FixedString fromCurrencyName, toCurrencyName;
    Real exchangeRatio;
    std::fscanf(stdin, F_NAME " # " F_NAME " # " F_PER "\n", fromCurrencyName.chars, toCurrencyName.chars,
                &exchangeRatio);
    fromCurrencyName.trimTrailingWhitespace();
    toCurrencyName.trimTrailingWhitespace();
    Currency fromCurrency = parseCurrency(fromCurrencyName);
    Currency toCurrency = parseCurrency(toCurrencyName);
    database.exchangeRates.push_back({fromCurrency, toCurrency, exchangeRatio});
  }
}

void StdinReader::readEvents() {
  while (readLine()) {
    if (parseStartOfDay()) {
      continue;
    }
    if (parseStartOfDay()) {
      continue;
    }
    if (parseEndOfDay()) {
      continue;
    }
    if (parseEndOfMonth()) {
      continue;
    }
    if (parseEndOfQuarter()) {
      continue;
    }
    if (parseEndOfHalfYear()) {
      continue;
    }
    if (parseEndOfYear()) {
      continue;
    }
    if (parseTelephoneCall()) {
      continue;
    }
    if (parseOnlineCreditPayment()) {
      continue;
    }
    if (parseOnlineDebitPayment()) {
      continue;
    }
    if (parseOnlineTransfer()) {
      continue;
    }
    if (parseOnlineSelfTransfer()) {
      continue;
    }
    if (parseOnlineInbound()) {
      continue;
    }
    if (parsePersonalAppeal()) {
      continue;
    }
    if (parseClientActivityReport()) {
      continue;
    }
    if (parseFindTransaction()) {
      continue;
    }
    if (parseLastTransactions()) {
      continue;
    }
    if (parseFindRegulars()) {
      continue;
    }
    if (parseFindRepeatedVisits()) {
      continue;
    }
  }
}

bool StdinReader::parseStartOfDay() {
  int n = 0;
  unsigned int date, hour, minute;
  if (std::sscanf(lineBuffer, F_TIME " # Start of Bank Day%n", &date, &hour, &minute, &n) && lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::StartOfDay startOfDay(dateTime);
    startOfDay.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseEndOfDay() {
  int n = 0;
  unsigned int date, hour, minute;
  if (std::sscanf(lineBuffer, F_TIME " # End of Bank Day%n", &date, &hour, &minute, &n) && lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::EndOfPeriod event(dateTime, Period::Day);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseEndOfMonth() {
  int n = 0;
  unsigned int date, hour, minute;
  if (std::sscanf(lineBuffer, F_TIME " # End of Bank Month%n", &date, &hour, &minute, &n) && lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::EndOfPeriod event(dateTime, Period::Month);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseEndOfQuarter() {
  int n = 0;
  unsigned int date, hour, minute;
  if (std::sscanf(lineBuffer, F_TIME " # End of Bank Quarter%n", &date, &hour, &minute, &n) && lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::EndOfPeriod event(dateTime, Period::QuarterYear);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseEndOfHalfYear() {
  int n = 0;
  unsigned int date, hour, minute;
  if (std::sscanf(lineBuffer, F_TIME " # End of Bank Semi-Annual period%n", &date, &hour, &minute, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::EndOfPeriod event(dateTime, Period::HalfYear);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseEndOfYear() {
  int n = 0;
  unsigned int date, hour, minute;
  if (std::sscanf(lineBuffer, F_TIME " # End of Bank Annual period%n", &date, &hour, &minute, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::EndOfPeriod event(dateTime, Period::Year);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseTelephoneCall() {
  int n = 0;
  unsigned int date, hour, minute;
  FixedString name;
  Integer accountId;
  if (std::sscanf(lineBuffer, F_TIME " # Telephone Balance Inquiry # " F_NAME " # " F_UID "%n", &date, &hour, &minute,
                  name.chars, &accountId, &n) &&
      lineBuffer[n] == '\n') {
    name.trimTrailingWhitespace();
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::TelephoneCall event(dateTime, name, accountId);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseOnlineCreditPayment() {
  int n = 0;
  unsigned int date, hour, minute;
  Integer accountId;
  FixedString currencyName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, F_TIME " # Online Credit Card Payment # " F_UID " # " F_NAME " # " F_MONEY "%n", &date,
                  &hour, &minute, &accountId, currencyName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    DateTime dateTime = DateTime::at(date, hour, minute);
    Currency currency = parseCurrency(currencyName);
    Money amount = makeMoney(amountInt, amountFrac);
    events::CreditCardPayment event(dateTime, accountId, amount, currency);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseOnlineDebitPayment() {
  int n = 0;
  unsigned int date, hour, minute;
  Integer accountId;
  FixedString currencyName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, F_TIME " # Online Debit Card Payment # " F_UID " # " F_NAME " # " F_MONEY "%n", &date,
                  &hour, &minute, &accountId, currencyName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    DateTime dateTime = DateTime::at(date, hour, minute);
    Currency currency = parseCurrency(currencyName);
    Money amount = makeMoney(amountInt, amountFrac);
    events::DebitCardPayment event(dateTime, accountId, amount, currency);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseOnlineTransfer() {
  int n = 0;
  unsigned int date, hour, minute;
  Integer fromId, toId;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, F_TIME " # Online Transfer # " F_UID " -> " F_UID " # " F_MONEY "%n", &date, &hour,
                  &minute, &fromId, &toId, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    Money amount = makeMoney(amountInt, amountFrac);
    events::OnlineTransfer event(dateTime, fromId, toId, amount);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseOnlineSelfTransfer() {
  int n = 0;
  unsigned int date, hour, minute;
  Integer fromId, toId;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, F_TIME " # Online Transfer Between My Accounts # " F_UID " -> " F_UID " # " F_MONEY "%n",
                  &date, &hour, &minute, &fromId, &toId, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    Money amount = makeMoney(amountInt, amountFrac);
    events::OnlineSelfTransfer event(dateTime, fromId, toId, amount);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseOnlineInbound() {
  int n = 0;
  unsigned int date, hour, minute;
  Integer accountId;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, F_TIME " # Online Inbound Transfer # " F_UID " # " F_MONEY "%n", &date, &hour, &minute,
                  &accountId, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    Money amount = makeMoney(amountInt, amountFrac);
    events::InboundPayment event(dateTime, accountId, amount);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parsePersonalAppeal() {
  int n = 0;
  unsigned int date, hour, minute;
  FixedString clientName, typeName;
  unsigned long long count;
  if (std::sscanf(lineBuffer, F_TIME " # Personal Appeal # " F_NAME " # " F_NAME " # " F_INT "%n", &date, &hour,
                  &minute, clientName.chars, typeName.chars, &count, &n) &&
      lineBuffer[n] == '\n') {
    clientName.trimTrailingWhitespace();
    typeName.trimTrailingWhitespace();
    DateTime dateTime = DateTime::at(date, hour, minute);
    Client::GeneralType type = parseGeneralType(typeName);
    events::ClientAppointment event(dateTime, clientName, type);
    for (unsigned long long i = 0; i < count; i++) {
      if (!readLine()) {
        break;
      }
      parseClientService(event);
    }
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseClientService(events::ClientAppointment &appeal) {
  if (parseCheckBalance(appeal)) {
    return true;
  }
  if (parseOpenAccount(appeal)) {
    return true;
  }
  if (parseCloseAccount(appeal)) {
    return true;
  }
  if (parseWithdrawFunds(appeal)) {
    return true;
  }
  if (parseTopUpFunds(appeal)) {
    return true;
  }
  if (parseLoanRequest(appeal)) {
    return true;
  }
  if (parseCreditCardRequest(appeal)) {
    return true;
  }
  if (parseCreditCardReceive(appeal)) {
    return true;
  }
  if (parseDepositRequest(appeal)) {
    return true;
  }
  if (parseDebitCardRequest(appeal)) {
    return true;
  }
  if (parseDebitCardReceive(appeal)) {
    return true;
  }
  if (parseCurrencyExchange(appeal)) {
    return true;
  }
  return false;
}

bool StdinReader::parseCheckBalance(events::ClientAppointment &appeal) {
  int n = 0;
  Integer accountId;
  if (std::sscanf(lineBuffer, "Balance Inquiry # " F_UID "%n", &accountId, &n) && lineBuffer[n] == '\n') {
    auto service = std::make_shared<events::CheckBalance>(accountId);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseOpenAccount(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyName;
  if (std::sscanf(lineBuffer, "Create Account # " F_NAME "%n", currencyName.chars, &n) && lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    Currency currency = parseCurrency(currencyName);
    auto service = std::make_shared<events::AccountRequest>(currency);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseCloseAccount(events::ClientAppointment &appeal) {
  int n = 0;
  Integer accountId;
  if (std::sscanf(lineBuffer, "Close account # " F_UID "%n", &accountId, &n) && lineBuffer[n] == '\n') {
    auto service = std::make_shared<events::CloseAccount>(accountId);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseWithdrawFunds(events::ClientAppointment &appeal) {
  int n = 0;
  Integer accountId;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, "Withdraw Funds # " F_UID " # " F_MONEY "%n", &accountId, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    Money amount = makeMoney(amountInt, amountFrac);
    auto service = std::make_shared<events::WithdrawFunds>(accountId, amount);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseTopUpFunds(events::ClientAppointment &appeal) {
  int n = 0;
  Integer accountId;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, "Top-up Funds # " F_UID " # " F_MONEY "%n", &accountId, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    Money amount = makeMoney(amountInt, amountFrac);
    auto service = std::make_shared<events::TopUpFunds>(accountId, amount);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseLoanRequest(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyName, chargePeriodName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, "Get Loan # " F_NAME " # " F_NAME " # " F_MONEY "%n", currencyName.chars,
                  chargePeriodName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    chargePeriodName.trimTrailingWhitespace();
    Money amount = makeMoney(amountInt, amountFrac);
    Currency currency = parseCurrency(currencyName);
    Period chargePeriod = parseChargePeriod(chargePeriodName);
    auto service = std::make_shared<events::LoanRequest>(amount, currency, chargePeriod);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseCreditCardRequest(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyName, chargePeriodName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, "Request Credit Card # " F_NAME " # " F_NAME " # " F_MONEY "%n", currencyName.chars,
                  chargePeriodName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    chargePeriodName.trimTrailingWhitespace();
    Money amount = makeMoney(amountInt, amountFrac);
    Currency currency = parseCurrency(currencyName);
    Period chargePeriod = parseChargePeriod(chargePeriodName);
    auto service = std::make_shared<events::CreditCardRequest>(amount, currency, chargePeriod);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseCreditCardReceive(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyName, chargePeriodName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, "Get Credit Card # " F_NAME " # " F_NAME " # " F_MONEY "%n", currencyName.chars,
                  chargePeriodName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    chargePeriodName.trimTrailingWhitespace();
    Money amount = makeMoney(amountInt, amountFrac);
    Currency currency = parseCurrency(currencyName);
    Period chargePeriod = parseChargePeriod(chargePeriodName);
    auto service = std::make_shared<events::CreditCardReceive>(amount, currency, chargePeriod);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseDepositRequest(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyName, depositTypeName, depositTermName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, "Make Deposit # " F_NAME " # " F_NAME " # " F_NAME " # " F_MONEY "%n", currencyName.chars,
                  depositTypeName.chars, depositTermName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    depositTypeName.trimTrailingWhitespace();
    depositTermName.trimTrailingWhitespace();
    Money amount = makeMoney(amountInt, amountFrac);
    Currency currency = parseCurrency(currencyName);
    Period payoutPeriod;
    Deposit::PayoutType payoutType;
    parseDepositType(depositTypeName, payoutPeriod, payoutType);
    Deposit::ActivePeriod activePeriod = parseDepositPeriod(depositTermName);

    auto service = std::make_shared<events::DepositRequest>(amount, currency, activePeriod, payoutPeriod);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseDebitCardRequest(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyName, depositTypeName, depositTermName;
  if (std::sscanf(lineBuffer, "Request Debit Card # " F_NAME " # " F_NAME "%n", currencyName.chars,
                  depositTypeName.chars, &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    depositTypeName.trimTrailingWhitespace();
    depositTermName.trimTrailingWhitespace();
    Currency currency = parseCurrency(currencyName);
    Period payoutPeriod;
    Deposit::PayoutType payoutType;
    parseDepositType(depositTypeName, payoutPeriod, payoutType);

    auto service = std::make_shared<events::DebitCardRequest>(currency, payoutType, payoutPeriod);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseDebitCardReceive(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyName, depositTypeName, depositTermName;
  if (std::sscanf(lineBuffer, "Get Debit Card # " F_NAME " # " F_NAME "%n", currencyName.chars, depositTypeName.chars,
                  &n) &&
      lineBuffer[n] == '\n') {
    currencyName.trimTrailingWhitespace();
    depositTypeName.trimTrailingWhitespace();
    depositTermName.trimTrailingWhitespace();
    Currency currency = parseCurrency(currencyName);
    Period payoutPeriod;
    Deposit::PayoutType payoutType;
    parseDepositType(depositTypeName, payoutPeriod, payoutType);

    auto service = std::make_shared<events::DebitCardReceive>(currency, payoutType, payoutPeriod);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseCurrencyExchange(events::ClientAppointment &appeal) {
  int n = 0;
  FixedString currencyFromName, currencyToName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, "Currency Exchange # " F_NAME " -> " F_NAME " # " F_MONEY "%n", currencyFromName.chars,
                  currencyToName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    currencyFromName.trimTrailingWhitespace();
    currencyToName.trimTrailingWhitespace();
    Money amount = makeMoney(amountInt, amountFrac);
    Currency currencyFrom = parseCurrency(currencyFromName);
    Currency currencyTo = parseCurrency(currencyToName);

    auto service = std::make_shared<events::CurrencyExchange>(amount, currencyFrom, currencyTo);
    appeal.services.push_back(std::move(service));
    return true;
  }
  return false;
}

bool StdinReader::parseClientActivityReport() {
  int n = 0;
  unsigned int date, hour, minute;
  Integer clientId;
  Date start, end;
  if (std::sscanf(lineBuffer, F_TIME " # Client Activity Report " F_UID " # " F_DATE " # " F_DATE "%n", &date, &hour,
                  &minute, &clientId, &start, &end, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::ClientActivityReport event(dateTime, clientId, start, end);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseFindTransaction() {
  int n = 0;
  unsigned int date, hour, minute;
  FixedString criterionName;
  unsigned long long amountInt;
  unsigned int amountFrac;
  if (std::sscanf(lineBuffer, F_TIME " # Find Transaction # " F_NAME " # " F_MONEY "%n", &date, &hour, &minute,
                  criterionName.chars, &amountInt, &amountFrac, &n) &&
      lineBuffer[n] == '\n') {
    criterionName.trimTrailingWhitespace();
    DateTime dateTime = DateTime::at(date, hour, minute);
    analytics::TransactionCriterion criterion = parseCriterion(criterionName);
    Money amount = makeMoney(amountInt, amountFrac);
    events::FindTransaction event(dateTime, criterion, amount);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseLastTransactions() {
  int n = 0;
  unsigned int date, hour, minute;
  if (std::sscanf(lineBuffer, F_TIME " # Last Transactions%n", &date, &hour, &minute, &n) && lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::LastTransactions event(dateTime);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseFindRegulars() {
  int n = 0;
  unsigned int date, hour, minute;
  Date start, end;
  if (std::sscanf(lineBuffer, F_TIME " # Find Regulars # " F_DATE " # " F_DATE "%n", &date, &hour, &minute, &start,
                  &end, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::FindRegulars event(dateTime, start, end);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::parseFindRepeatedVisits() {
  int n = 0;
  unsigned int date, hour, minute;
  Date dateA, dateB;
  if (std::sscanf(lineBuffer, F_TIME " # Find Repeated Visits # " F_DATE " # " F_DATE "%n", &date, &hour, &minute,
                  &dateA, &dateB, &n) &&
      lineBuffer[n] == '\n') {
    DateTime dateTime = DateTime::at(date, hour, minute);
    events::FindRepeatedVisits event(dateTime, dateA, dateB);
    event.accept(bank);
    return true;
  }
  return false;
}

bool StdinReader::readLine() {
  if (!std::fgets(lineBuffer, sizeof(lineBuffer), stdin)) {
    lineBuffer[0] = '\0';
    return false;
  }
  return true;
}
