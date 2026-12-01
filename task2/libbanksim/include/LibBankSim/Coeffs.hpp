#ifndef __LIBBANKSIM_COEFFS_HPP__
#define __LIBBANKSIM_COEFFS_HPP__

#include <LibBankSim/Model.hpp>
#include <optional>

#include "LibBankSim/Events.hpp"

namespace bank {

constexpr Real LoanFeePercentage = 0.001;

constexpr Real CloseFeePercentage = 0.015;
constexpr Money MinCloseFee = 10;

constexpr Real WithdrawFeePercentage = 0.0025;
constexpr Money MinWithdrawFee = 2.5;

constexpr Real TopUpFeePercentage = 0.0001;
constexpr Money MinTopUpFee = 1;

constexpr Real TransferFeePercentage = 0.01;

struct LimitRateEntry {
  Client::Type clientType;
  Currency currency;

  Money accountOpenFee;
  Integer maxAccounts;

  Real loanRate;
  Money loanLimit;

  Money creditCardRate;
};

struct DepositInfoEntry {
  Client::Type clientType;
  Currency currency;
  Deposit::ActivePeriod activePeriod;

  Money rate;
};

struct DebitCardInfoEntry {
  Client::Type clientType;
  Currency currency;
  Deposit::PayoutType payoutType;

  Money rate;
};

class EmployeeTimeInfo : events::ClientServiceVisitor {
 public:
  EmployeeTimeInfo(std::optional<Client::Type> clientType, events::ClientService &service) : clientType(clientType) {
    service.accept(*this);
  }

  std::optional<EmployeeInfo::Type> getEmployeeType() const { return employeeType; }
  Time getServiceTime() const { return serviceTime; }

 private:
  void visit(events::CheckBalance &) override;
  void visit(events::AccountRequest &) override;
  void visit(events::CloseAccount &) override;
  void visit(events::WithdrawFunds &) override;
  void visit(events::TopUpFunds &) override;
  void visit(events::LoanRequest &) override;
  void visit(events::CreditCardRequest &) override;
  void visit(events::CreditCardReceive &) override;
  void visit(events::DepositRequest &) override;
  void visit(events::DebitCardRequest &) override;
  void visit(events::DebitCardReceive &) override;
  void visit(events::CurrencyExchange &) override;

  Time serviceTime = Time::zero();
  std::optional<EmployeeInfo::Type> employeeType = std::nullopt;
  std::optional<Client::Type> clientType;
};

const LimitRateEntry &limitRateInfo(Client::Type clientType, Currency currency);
const DepositInfoEntry &depositInfo(Client::Type clientType, Currency currency, Deposit::ActivePeriod activePeriod);
const DebitCardInfoEntry &debitCardInfo(Client::Type clientType, Currency currency, Deposit::PayoutType payoutType);
Money maxFreeMonthlyPayments(Currency currency);

}  // namespace bank

#endif  // __LIBBANKSIM_COEFFS_HPP__
