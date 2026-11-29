#ifndef __LIBBANKSIM_COEFFS_HPP__
#define __LIBBANKSIM_COEFFS_HPP__

#include <LibBankSim/Model.hpp>

namespace bank {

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

}

#endif // __LIBBANKSIM_COEFFS_HPP__
