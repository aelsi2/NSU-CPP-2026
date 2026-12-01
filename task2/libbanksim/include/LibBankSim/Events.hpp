#ifndef __LIBBANKSIM_EVENTS_HPP__
#define __LIBBANKSIM_EVENTS_HPP__

#include <memory>

#include "LibBankSim/Data.hpp"
#include "LibBankSim/Model.hpp"

namespace bank {

namespace events {

struct StartOfDay;
struct EndOfPeriod;
struct TelephoneCall;
struct CreditCardPayment;
struct DebitCardPayment;
struct OnlineTransfer;
struct OnlineSelfTransfer;
struct InboundPayment;
struct ClientAppointment;

struct ClientService;
struct CheckBalance;
struct AccountRequest;
struct CloseAccount;
struct WithdrawFunds;
struct TopUpFunds;
struct LoanRequest;
struct CreditCardRequest;
struct CreditCardReceive;
struct DepositRequest;
struct DebitCardRequest;
struct DebitCardReceive;
struct CurrencyExchange;

struct BankEventVisitor {
  virtual void visit(StartOfDay &event) = 0;
  virtual void visit(EndOfPeriod &event) = 0;
  virtual void visit(TelephoneCall &event) = 0;
  virtual void visit(CreditCardPayment &event) = 0;
  virtual void visit(DebitCardPayment &event) = 0;
  virtual void visit(OnlineTransfer &event) = 0;
  virtual void visit(OnlineSelfTransfer &event) = 0;
  virtual void visit(InboundPayment &event) = 0;
  virtual void visit(ClientAppointment &event) = 0;
};

struct ClientServiceVisitor {
  virtual void visit(CheckBalance &service) = 0;
  virtual void visit(AccountRequest &service) = 0;
  virtual void visit(CloseAccount &service) = 0;
  virtual void visit(WithdrawFunds &service) = 0;
  virtual void visit(TopUpFunds &service) = 0;
  virtual void visit(LoanRequest &service) = 0;
  virtual void visit(CreditCardRequest &service) = 0;
  virtual void visit(CreditCardReceive &service) = 0;
  virtual void visit(DepositRequest &service) = 0;
  virtual void visit(DebitCardRequest &service) = 0;
  virtual void visit(DebitCardReceive &service) = 0;
  virtual void visit(CurrencyExchange &service) = 0;
};

struct BankEvent {
  DateTime dateTime;

  virtual ~BankEvent() = default;
  virtual void accept(BankEventVisitor &visitor) = 0;
};

struct StartOfDay : public BankEvent {
  StartOfDay() {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }
};

struct EndOfPeriod : public BankEvent {
  EndOfPeriod(Period period) : period(period) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Period period;
};

struct TelephoneCall : public BankEvent {
  TelephoneCall(FixedString name, Integer accountId) : name(name), accountId(accountId) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  FixedString name;
  Integer accountId;
};

struct CreditCardPayment : public BankEvent {
  CreditCardPayment(Integer accountId, Money amount, Currency currency)
      : accountId(accountId), amount(amount), currency(currency) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct DebitCardPayment : public BankEvent {
  DebitCardPayment(Integer accountId, Money amount, Currency currency)
      : accountId(accountId), amount(amount), currency(currency) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct OnlineTransfer : public BankEvent {
  OnlineTransfer(Integer fromId, Integer toId, Money amount) : fromId(fromId), toId(toId), amount(amount) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer fromId;
  Integer toId;
  Money amount;
};

struct OnlineSelfTransfer : public BankEvent {
  OnlineSelfTransfer(Integer fromId, Integer toId, Money amount) : fromId(fromId), toId(toId), amount(amount) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer fromId;
  Integer toId;
  Money amount;
};

struct InboundPayment : public BankEvent {
  InboundPayment(Integer accountId, Money amount, Currency currency)
      : accountId(accountId), amount(amount), currency(currency) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct ClientAppointment : public BankEvent {
  ClientAppointment(FixedString name, Client::GeneralType type) : name(name), type(type) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  FixedString name;
  Client::GeneralType type;
  FixedVector<std::shared_ptr<ClientService>, 20> services;
};

struct ClientService {
  virtual void accept(ClientServiceVisitor &visitor) = 0;
  bool operator==(const ClientService &) const = default;
};

struct CheckBalance : public ClientService {
  CheckBalance(Integer accountId) : accountId(accountId) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
};

struct AccountRequest : public ClientService {
  AccountRequest(Currency currency) : currency(currency) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Currency currency;
};

struct CloseAccount : public ClientService {
  CloseAccount(Integer accountId) : accountId(accountId) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
};

struct WithdrawFunds : public ClientService {
  WithdrawFunds(Integer accountId, Money amount) : accountId(accountId), amount(amount) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
};

struct TopUpFunds : public ClientService {
  TopUpFunds(Integer accountId, Money amount) : accountId(accountId), amount(amount) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
};

struct LoanRequest : public ClientService {
  LoanRequest(Money amount, Currency currency, Period chargePeriod)
      : amount(amount), currency(currency), chargePeriod(chargePeriod) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money amount;
  Currency currency;
  Period chargePeriod;
};

struct CreditCardRequest : public ClientService {
  CreditCardRequest(Money amount, Currency currency, Period chargePeriod)
      : amount(amount), currency(currency), chargePeriod(chargePeriod) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  bool operator==(const CreditCardRequest &) const = default;

  Money amount;
  Currency currency;
  Period chargePeriod;
};

struct CreditCardReceive : public ClientService {
  CreditCardReceive(Money amount, Currency currency, Period chargePeriod)
      : amount(amount), currency(currency), chargePeriod(chargePeriod) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money amount;
  Currency currency;
  Period chargePeriod;
};

struct DepositRequest : public ClientService {
  DepositRequest(Money amount, Currency currency, Deposit::ActivePeriod activePeriod, Period payoutPeriod)
      : amount(amount), currency(currency), activePeriod(activePeriod), payoutPeriod(payoutPeriod) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money amount;
  Currency currency;
  Deposit::ActivePeriod activePeriod;
  Period payoutPeriod;
};

struct DebitCardRequest : public ClientService {
  DebitCardRequest(Currency currency, Deposit::PayoutType payoutType, Period payoutPeriod)
      : currency(currency), payoutType(payoutType), payoutPeriod(payoutPeriod) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  bool operator==(const DebitCardRequest &) const = default;

  Currency currency;
  Deposit::PayoutType payoutType;
  Period payoutPeriod;
};

struct DebitCardReceive : public ClientService {
  DebitCardReceive(Currency currency, Deposit::PayoutType payoutType, Period payoutPeriod)
      : currency(currency), payoutType(payoutType), payoutPeriod(payoutPeriod) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Currency currency;
  Deposit::PayoutType payoutType;
  Period payoutPeriod;
};

struct CurrencyExchange : public ClientService {
  CurrencyExchange(Money fromAmount, Currency fromCurrency, Currency toCurrency)
      : fromAmount(fromAmount), fromCurrency(fromCurrency), toCurrency(toCurrency) {}

  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money fromAmount;
  Currency fromCurrency;
  Currency toCurrency;
};

}  // namespace events
}  // namespace bank

#endif  // __LIBBANKSIM_EVENTS_HPP__
