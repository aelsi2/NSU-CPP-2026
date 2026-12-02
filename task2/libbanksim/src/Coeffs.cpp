#include <LibBankSim/Coeffs.hpp>

using namespace bank;

namespace {

constexpr LimitRateEntry LimitRateTable[] = {
    {Client::Type::Individual, Currency::RUB, 10000, 3, 0.122, 3000000, 0.245},
    {Client::Type::Individual, Currency::YUAN, 2000, 1, 0.043, 600000, 0.16},
    {Client::Type::Individual, Currency::USD, 100, 1, 0.021, 15000, 0.09},
    {Client::Type::Individual, Currency::EUR, 100, 1, 0.019, 20000, 0.085},
    {Client::Type::VIPIndividual, Currency::RUB, 4000, 5, 0.099, 15000000, 0.212},
    {Client::Type::VIPIndividual, Currency::YUAN, 1000, 5, 0.04, 1200000, 0.156},
    {Client::Type::VIPIndividual, Currency::USD, 50, 3, 0.015, 95000, 0.072},
    {Client::Type::VIPIndividual, Currency::EUR, 50, 3, 0.011, 100000, 0.075},
    {Client::Type::LegalEntity, Currency::RUB, 25000, 10, 0.167, 50000000, 0.301},
    {Client::Type::LegalEntity, Currency::YUAN, 5000, 5, 0.063, 10000000, 0.201},
    {Client::Type::LegalEntity, Currency::USD, 200, 5, 0.041, 600000, 0.134},
    {Client::Type::LegalEntity, Currency::EUR, 200, 5, 0.032, 750000, 0.147},
    {Client::Type::VIPLegalEntity, Currency::RUB, 15000, 25, 0.15, 100000000, 0.297},
    {Client::Type::VIPLegalEntity, Currency::YUAN, 2000, 15, 0.058, 25000000, 0.187},
    {Client::Type::VIPLegalEntity, Currency::USD, 100, 10, 0.036, 1000000, 0.122},
    {Client::Type::VIPLegalEntity, Currency::EUR, 100, 10, 0.031, 1300000, 0.128},
};

constexpr std::size_t LimitRateTableSize = sizeof(LimitRateTable) / sizeof(LimitRateEntry);

constexpr DepositInfoEntry DepositInfoTable[] = {
    {Client::Type::Individual, Currency::RUB, Deposit::ActivePeriod::QuarterYear, 0.09},
    {Client::Type::Individual, Currency::YUAN, Deposit::ActivePeriod::QuarterYear, 0.026},
    {Client::Type::Individual, Currency::USD, Deposit::ActivePeriod::QuarterYear, 0.013},
    {Client::Type::Individual, Currency::EUR, Deposit::ActivePeriod::QuarterYear, 0.007},
    {Client::Type::VIPIndividual, Currency::RUB, Deposit::ActivePeriod::QuarterYear, 0.099},
    {Client::Type::VIPIndividual, Currency::YUAN, Deposit::ActivePeriod::QuarterYear, 0.032},
    {Client::Type::VIPIndividual, Currency::USD, Deposit::ActivePeriod::QuarterYear, 0.017},
    {Client::Type::VIPIndividual, Currency::EUR, Deposit::ActivePeriod::QuarterYear, 0.011},
    {Client::Type::LegalEntity, Currency::RUB, Deposit::ActivePeriod::QuarterYear, 0.103},
    {Client::Type::LegalEntity, Currency::YUAN, Deposit::ActivePeriod::QuarterYear, 0.029},
    {Client::Type::LegalEntity, Currency::USD, Deposit::ActivePeriod::QuarterYear, 0.014},
    {Client::Type::LegalEntity, Currency::EUR, Deposit::ActivePeriod::QuarterYear, 0.011},
    {Client::Type::VIPLegalEntity, Currency::RUB, Deposit::ActivePeriod::QuarterYear, 0.103},
    {Client::Type::VIPLegalEntity, Currency::YUAN, Deposit::ActivePeriod::QuarterYear, 0.029},
    {Client::Type::VIPLegalEntity, Currency::USD, Deposit::ActivePeriod::QuarterYear, 0.014},
    {Client::Type::VIPLegalEntity, Currency::EUR, Deposit::ActivePeriod::QuarterYear, 0.011},
    {Client::Type::Individual, Currency::RUB, Deposit::ActivePeriod::HalfYear, 0.097},
    {Client::Type::Individual, Currency::YUAN, Deposit::ActivePeriod::HalfYear, 0.028},
    {Client::Type::Individual, Currency::USD, Deposit::ActivePeriod::HalfYear, 0.015},
    {Client::Type::Individual, Currency::EUR, Deposit::ActivePeriod::HalfYear, 0.011},
    {Client::Type::VIPIndividual, Currency::RUB, Deposit::ActivePeriod::HalfYear, 0.101},
    {Client::Type::VIPIndividual, Currency::YUAN, Deposit::ActivePeriod::HalfYear, 0.035},
    {Client::Type::VIPIndividual, Currency::USD, Deposit::ActivePeriod::HalfYear, 0.02},
    {Client::Type::VIPIndividual, Currency::EUR, Deposit::ActivePeriod::HalfYear, 0.017},
    {Client::Type::LegalEntity, Currency::RUB, Deposit::ActivePeriod::HalfYear, 0.112},
    {Client::Type::LegalEntity, Currency::YUAN, Deposit::ActivePeriod::HalfYear, 0.034},
    {Client::Type::LegalEntity, Currency::USD, Deposit::ActivePeriod::HalfYear, 0.019},
    {Client::Type::LegalEntity, Currency::EUR, Deposit::ActivePeriod::HalfYear, 0.015},
    {Client::Type::VIPLegalEntity, Currency::RUB, Deposit::ActivePeriod::HalfYear, 0.112},
    {Client::Type::VIPLegalEntity, Currency::YUAN, Deposit::ActivePeriod::HalfYear, 0.034},
    {Client::Type::VIPLegalEntity, Currency::USD, Deposit::ActivePeriod::HalfYear, 0.019},
    {Client::Type::VIPLegalEntity, Currency::EUR, Deposit::ActivePeriod::HalfYear, 0.015},
    {Client::Type::Individual, Currency::RUB, Deposit::ActivePeriod::Year, 0.115},
    {Client::Type::Individual, Currency::YUAN, Deposit::ActivePeriod::Year, 0.039},
    {Client::Type::Individual, Currency::USD, Deposit::ActivePeriod::Year, 0.018},
    {Client::Type::Individual, Currency::EUR, Deposit::ActivePeriod::Year, 0.015},
    {Client::Type::VIPIndividual, Currency::RUB, Deposit::ActivePeriod::Year, 0.119},
    {Client::Type::VIPIndividual, Currency::YUAN, Deposit::ActivePeriod::Year, 0.038},
    {Client::Type::VIPIndividual, Currency::USD, Deposit::ActivePeriod::Year, 0.023},
    {Client::Type::VIPIndividual, Currency::EUR, Deposit::ActivePeriod::Year, 0.018},
    {Client::Type::LegalEntity, Currency::RUB, Deposit::ActivePeriod::Year, 0.12},
    {Client::Type::LegalEntity, Currency::YUAN, Deposit::ActivePeriod::Year, 0.037},
    {Client::Type::LegalEntity, Currency::USD, Deposit::ActivePeriod::Year, 0.023},
    {Client::Type::LegalEntity, Currency::EUR, Deposit::ActivePeriod::Year, 0.021},
    {Client::Type::VIPLegalEntity, Currency::RUB, Deposit::ActivePeriod::Year, 0.12},
    {Client::Type::VIPLegalEntity, Currency::YUAN, Deposit::ActivePeriod::Year, 0.037},
    {Client::Type::VIPLegalEntity, Currency::USD, Deposit::ActivePeriod::Year, 0.023},
    {Client::Type::VIPLegalEntity, Currency::EUR, Deposit::ActivePeriod::Year, 0.021},
    {Client::Type::Individual, Currency::RUB, Deposit::ActivePeriod::TwoYears, 0.121},
    {Client::Type::Individual, Currency::YUAN, Deposit::ActivePeriod::TwoYears, 0.041},
    {Client::Type::Individual, Currency::USD, Deposit::ActivePeriod::TwoYears, 0.02},
    {Client::Type::Individual, Currency::EUR, Deposit::ActivePeriod::TwoYears, 0.019},
    {Client::Type::VIPIndividual, Currency::RUB, Deposit::ActivePeriod::TwoYears, 0.123},
    {Client::Type::VIPIndividual, Currency::YUAN, Deposit::ActivePeriod::TwoYears, 0.041},
    {Client::Type::VIPIndividual, Currency::USD, Deposit::ActivePeriod::TwoYears, 0.025},
    {Client::Type::VIPIndividual, Currency::EUR, Deposit::ActivePeriod::TwoYears, 0.019},
    {Client::Type::LegalEntity, Currency::RUB, Deposit::ActivePeriod::TwoYears, 0.124},
    {Client::Type::LegalEntity, Currency::YUAN, Deposit::ActivePeriod::TwoYears, 0.042},
    {Client::Type::LegalEntity, Currency::USD, Deposit::ActivePeriod::TwoYears, 0.023},
    {Client::Type::LegalEntity, Currency::EUR, Deposit::ActivePeriod::TwoYears, 0.022},
    {Client::Type::VIPLegalEntity, Currency::RUB, Deposit::ActivePeriod::TwoYears, 0.124},
    {Client::Type::VIPLegalEntity, Currency::YUAN, Deposit::ActivePeriod::TwoYears, 0.042},
    {Client::Type::VIPLegalEntity, Currency::USD, Deposit::ActivePeriod::TwoYears, 0.023},
    {Client::Type::VIPLegalEntity, Currency::EUR, Deposit::ActivePeriod::TwoYears, 0.022},
};

constexpr std::size_t DepositInfoTableSize = sizeof(DepositInfoTable) / sizeof(DepositInfoEntry);

constexpr DebitCardInfoEntry DebitCardInfoTable[] = {
    {Client::Type::Individual, Currency::RUB, Deposit::PayoutType::CurrentBalance, 0.039},
    {Client::Type::Individual, Currency::RUB, Deposit::PayoutType::MinBalance, 0.045},
    {Client::Type::Individual, Currency::YUAN, Deposit::PayoutType::CurrentBalance, 0.021},
    {Client::Type::Individual, Currency::YUAN, Deposit::PayoutType::MinBalance, 0.024},
    {Client::Type::Individual, Currency::USD, Deposit::PayoutType::CurrentBalance, 0.007},
    {Client::Type::Individual, Currency::USD, Deposit::PayoutType::MinBalance, 0.009},
    {Client::Type::Individual, Currency::EUR, Deposit::PayoutType::CurrentBalance, 0.0074},
    {Client::Type::Individual, Currency::EUR, Deposit::PayoutType::MinBalance, 0.0083},
    {Client::Type::VIPIndividual, Currency::RUB, Deposit::PayoutType::CurrentBalance, 0.053},
    {Client::Type::VIPIndividual, Currency::RUB, Deposit::PayoutType::MinBalance, 0.057},
    {Client::Type::VIPIndividual, Currency::YUAN, Deposit::PayoutType::CurrentBalance, 0.025},
    {Client::Type::VIPIndividual, Currency::YUAN, Deposit::PayoutType::MinBalance, 0.031},
    {Client::Type::VIPIndividual, Currency::USD, Deposit::PayoutType::CurrentBalance, 0.01},
    {Client::Type::VIPIndividual, Currency::USD, Deposit::PayoutType::MinBalance, 0.012},
    {Client::Type::VIPIndividual, Currency::EUR, Deposit::PayoutType::CurrentBalance, 0.009},
    {Client::Type::VIPIndividual, Currency::EUR, Deposit::PayoutType::MinBalance, 0.0115},
    {Client::Type::LegalEntity, Currency::RUB, Deposit::PayoutType::CurrentBalance, 0.042},
    {Client::Type::LegalEntity, Currency::RUB, Deposit::PayoutType::MinBalance, 0.051},
    {Client::Type::LegalEntity, Currency::YUAN, Deposit::PayoutType::CurrentBalance, 0.032},
    {Client::Type::LegalEntity, Currency::YUAN, Deposit::PayoutType::MinBalance, 0.037},
    {Client::Type::LegalEntity, Currency::USD, Deposit::PayoutType::CurrentBalance, 0.017},
    {Client::Type::LegalEntity, Currency::USD, Deposit::PayoutType::MinBalance, 0.019},
    {Client::Type::LegalEntity, Currency::EUR, Deposit::PayoutType::CurrentBalance, 0.014},
    {Client::Type::LegalEntity, Currency::EUR, Deposit::PayoutType::MinBalance, 0.016},
    {Client::Type::VIPLegalEntity, Currency::RUB, Deposit::PayoutType::CurrentBalance, 0.062},
    {Client::Type::VIPLegalEntity, Currency::RUB, Deposit::PayoutType::MinBalance, 0.067},
    {Client::Type::VIPLegalEntity, Currency::YUAN, Deposit::PayoutType::CurrentBalance, 0.049},
    {Client::Type::VIPLegalEntity, Currency::YUAN, Deposit::PayoutType::MinBalance, 0.051},
    {Client::Type::VIPLegalEntity, Currency::USD, Deposit::PayoutType::CurrentBalance, 0.021},
    {Client::Type::VIPLegalEntity, Currency::USD, Deposit::PayoutType::MinBalance, 0.023},
    {Client::Type::VIPLegalEntity, Currency::EUR, Deposit::PayoutType::CurrentBalance, 0.0195},
    {Client::Type::VIPLegalEntity, Currency::EUR, Deposit::PayoutType::MinBalance, 0.023},
};

constexpr std::size_t DebitCardInfoTableSize = sizeof(DebitCardInfoTable) / sizeof(DebitCardInfoEntry);

}  // namespace

const LimitRateEntry &bank::limitRateInfo(Client::Type clientType, Currency currency) {
  for (std::size_t index = 0; index < LimitRateTableSize; index++) {
    const auto &entry = LimitRateTable[index];
    if (entry.clientType == clientType && entry.currency == currency) {
      return entry;
    }
  }
  assert(false && "LimitRateEntry not found");
}

const DepositInfoEntry &bank::depositInfo(Client::Type clientType, Currency currency,
                                          Deposit::ActivePeriod activePeriod) {
  for (std::size_t index = 0; index < DepositInfoTableSize; index++) {
    const auto &entry = DepositInfoTable[index];
    if (entry.clientType == clientType && entry.currency == currency && entry.activePeriod == activePeriod) {
      return entry;
    }
  }
  assert(false && "DepositInfoEntry not found");
}

const DebitCardInfoEntry &bank::debitCardInfo(Client::Type clientType, Currency currency,
                                              Deposit::PayoutType payoutType) {
  for (std::size_t index = 0; index < DebitCardInfoTableSize; index++) {
    const auto &entry = DebitCardInfoTable[index];
    if (entry.clientType == clientType && entry.currency == currency && entry.payoutType == payoutType) {
      return entry;
    }
  }
  assert(false && "DebitCardInfoEntry not found");
}

Money bank::maxFreeMonthlyPayments(Currency currency) {
  switch (currency) {
    case Currency::RUB:
      return 100000.0;
    case Currency::YUAN:
      return 10000.0;
    case Currency::USD:
      return 1000.0;
    case Currency::EUR:
      return 1000.0;
  }
  return 0.0;
}

void EmployeeTimeInfo::visit(events::CheckBalance &) {
  if (!clientType) {
    return;
  }
  if (Client::isVIP(clientType.value())) {
    employeeType = EmployeeInfo::Type::VipClientManager;
  } else {
    employeeType = EmployeeInfo::Type::ClientManager;
  }
  serviceTime = Time::minutes(5);
}

void EmployeeTimeInfo::visit(events::AccountRequest &) {
  if (clientType && Client::isVIP(clientType.value())) {
    employeeType = EmployeeInfo::Type::VipClientManager;
  } else {
    employeeType = EmployeeInfo::Type::ClientManager;
  }
  serviceTime = Time::minutes(10);
}

void EmployeeTimeInfo::visit(events::CloseAccount &) {
  if (!clientType) {
    return;
  }
  if (clientType && Client::isVIP(clientType.value())) {
    employeeType = EmployeeInfo::Type::VipClientManager;
  } else {
    employeeType = EmployeeInfo::Type::ClientManager;
  }
  serviceTime = Time::minutes(25);
}

void EmployeeTimeInfo::visit(events::WithdrawFunds &) {
  if (!clientType) {
    return;
  }
  employeeType = EmployeeInfo::Type::CashDesk;
  serviceTime = Time::minutes(10);
}

void EmployeeTimeInfo::visit(events::TopUpFunds &) {
  if (!clientType) {
    return;
  }
  employeeType = EmployeeInfo::Type::CashDesk;
  serviceTime = Time::minutes(5);
}

void EmployeeTimeInfo::visit(events::LoanRequest &) {
  if (!clientType) {
    return;
  }
  employeeType = EmployeeInfo::Type::CashDesk;
  serviceTime = Time::minutes(45);
}

void EmployeeTimeInfo::visit(events::CreditCardRequest &) {
  if (!clientType) {
    return;
  }
  switch (clientType.value()) {
    case Client::Type::Individual:
      employeeType = EmployeeInfo::Type::ClientManager;
      break;
    case Client::Type::VIPIndividual:
      employeeType = EmployeeInfo::Type::VipClientManager;
      break;
    case Client::Type::VIPLegalEntity:
      employeeType = EmployeeInfo::Type::VipClientManager;
      break;
    case Client::Type::LegalEntity:
      return;
  }
  serviceTime = Time::minutes(10);
}

void EmployeeTimeInfo::visit(events::CreditCardReceive &) {
  if (!clientType) {
    return;
  }
  switch (clientType.value()) {
    case Client::Type::Individual:
      employeeType = EmployeeInfo::Type::ClientManager;
      break;
    case Client::Type::VIPIndividual:
      employeeType = EmployeeInfo::Type::VipClientManager;
      break;
    case Client::Type::VIPLegalEntity:
      employeeType = EmployeeInfo::Type::VipClientManager;
      break;
    case Client::Type::LegalEntity:
      return;
  }
  serviceTime = Time::minutes(5);
}

void EmployeeTimeInfo::visit(events::DepositRequest &) {
  if (!clientType) {
    return;
  }
  switch (clientType.value()) {
    case Client::Type::Individual:
      employeeType = EmployeeInfo::Type::ClientManager;
      break;
    case Client::Type::VIPIndividual:
      employeeType = EmployeeInfo::Type::VipClientManager;
      break;
    case Client::Type::VIPLegalEntity:
      employeeType = EmployeeInfo::Type::VipClientManager;
      break;
    case Client::Type::LegalEntity:
      return;
  }
  serviceTime = Time::minutes(20);
}

void EmployeeTimeInfo::visit(events::DebitCardRequest &) {
  if (clientType && Client::isVIP(clientType.value())) {
    employeeType = EmployeeInfo::Type::VipClientManager;
  } else {
    employeeType = EmployeeInfo::Type::ClientManager;
  }
  serviceTime = Time::minutes(10);
}

void EmployeeTimeInfo::visit(events::DebitCardReceive &) {
  if (clientType && Client::isVIP(clientType.value())) {
    employeeType = EmployeeInfo::Type::VipClientManager;
  } else {
    employeeType = EmployeeInfo::Type::ClientManager;
  }
  serviceTime = Time::minutes(5);
}

void EmployeeTimeInfo::visit(events::CurrencyExchange &) {
  if (!clientType) {
    return;
  }
  switch (clientType.value()) {
    case Client::Type::Individual:
    case Client::Type::VIPIndividual:
    case Client::Type::VIPLegalEntity:
      employeeType = EmployeeInfo::Type::CashDesk;
      break;
    case Client::Type::LegalEntity:
      return;
  }
  serviceTime = Time::minutes(10);
}
