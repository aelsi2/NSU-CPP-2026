#ifndef __LIBBANKSIM_COEFFS_HPP__
#define __LIBBANKSIM_COEFFS_HPP__

#include <LibBankSim/Model.hpp>

namespace bank {

constexpr Real LoanFeePercentage = 0.001;

constexpr Real CloseFeePercentage = 0.015;
constexpr Money MinCloseFee = 10;

constexpr Real WithdrawFeePercentage = 0.0025;
constexpr Money MinWithdrawFee = 2.5;

constexpr Real TopUpFeePercentage = 0.001;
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

const LimitRateEntry &limitRateInfo(Client::Type clientType, Currency currency);
const DepositInfoEntry &depositInfo(Client::Type clientType, Currency currency, Deposit::ActivePeriod activePeriod);
const DebitCardInfoEntry &debitCardInfo(Client::Type clientType, Currency currency, Deposit::PayoutType payoutType);
Money maxFreeMonthlyPayments(Currency currency);

}

#endif // __LIBBANKSIM_COEFFS_HPP__
