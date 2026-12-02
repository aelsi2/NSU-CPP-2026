#ifndef __LIBBANKSIM_EVENTS_HPP__
#define __LIBBANKSIM_EVENTS_HPP__

#include <memory>

#include "LibBankSim/Analytics.hpp"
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

struct ClientActivityReport;
struct FindTransaction;
struct LastTransactions;
struct FindRegulars;
struct FindRepeatedVisits;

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
  virtual void visit(StartOfDay &) {}
  virtual void visit(EndOfPeriod &) {}
  virtual void visit(TelephoneCall &) {}
  virtual void visit(CreditCardPayment &) {}
  virtual void visit(DebitCardPayment &) {}
  virtual void visit(OnlineTransfer &) {}
  virtual void visit(OnlineSelfTransfer &) {}
  virtual void visit(InboundPayment &) {}
  virtual void visit(ClientAppointment &) {}
  virtual void visit(ClientActivityReport &) {}
  virtual void visit(FindTransaction &) {}
  virtual void visit(LastTransactions &) {}
  virtual void visit(FindRegulars &) {}
  virtual void visit(FindRepeatedVisits &) {}
};

struct ClientServiceVisitor {
  virtual void visit(CheckBalance &) {}
  virtual void visit(AccountRequest &) {}
  virtual void visit(CloseAccount &) {}
  virtual void visit(WithdrawFunds &) {}
  virtual void visit(TopUpFunds &) {}
  virtual void visit(LoanRequest &) {}
  virtual void visit(CreditCardRequest &) {}
  virtual void visit(CreditCardReceive &) {}
  virtual void visit(DepositRequest &) {}
  virtual void visit(DebitCardRequest &) {}
  virtual void visit(DebitCardReceive &) {}
  virtual void visit(CurrencyExchange &) {}
};

struct BankEvent {
  DateTime dateTime;

  BankEvent(DateTime dateTime) : dateTime(dateTime) {}

  virtual ~BankEvent() = default;
  virtual void accept(BankEventVisitor &visitor) = 0;
};

struct StartOfDay : public BankEvent {
  StartOfDay(DateTime dateTime) : BankEvent(dateTime) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }
};

struct EndOfPeriod : public BankEvent {
  EndOfPeriod(DateTime dateTime, Period period) : BankEvent(dateTime), period(period) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Period period;
};

struct TelephoneCall : public BankEvent {
  TelephoneCall(DateTime dateTime, FixedString name, Integer accountId)
      : BankEvent(dateTime), name(name), accountId(accountId) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  FixedString name;
  Integer accountId;
};

struct CreditCardPayment : public BankEvent {
  CreditCardPayment(DateTime dateTime, Integer accountId, Money amount, Currency currency)
      : BankEvent(dateTime), accountId(accountId), amount(amount), currency(currency) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct DebitCardPayment : public BankEvent {
  DebitCardPayment(DateTime dateTime, Integer accountId, Money amount, Currency currency)
      : BankEvent(dateTime), accountId(accountId), amount(amount), currency(currency) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct OnlineTransfer : public BankEvent {
  OnlineTransfer(DateTime dateTime, Integer fromId, Integer toId, Money amount)
      : BankEvent(dateTime), fromId(fromId), toId(toId), amount(amount) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer fromId;
  Integer toId;
  Money amount;
};

struct OnlineSelfTransfer : public BankEvent {
  OnlineSelfTransfer(DateTime dateTime, Integer fromId, Integer toId, Money amount)
      : BankEvent(dateTime), fromId(fromId), toId(toId), amount(amount) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer fromId;
  Integer toId;
  Money amount;
};

struct InboundPayment : public BankEvent {
  InboundPayment(DateTime dateTime, Integer accountId, Money amount)
      : BankEvent(dateTime), accountId(accountId), amount(amount) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
};

struct ClientActivityReport : public BankEvent {
  ClientActivityReport(DateTime dateTime, Integer clientId, Date start, Date end)
      : BankEvent(dateTime), clientId(clientId), start(start), end(end) {}
  
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer clientId;
  Date start;
  Date end;
};

struct FindTransaction : public BankEvent {
  FindTransaction(DateTime dateTime, analytics::TransactionCriterion criterion, Money amount)
      : BankEvent(dateTime), criterion(criterion), amount(amount) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  analytics::TransactionCriterion criterion;
  Money amount;
};

struct LastTransactions : public BankEvent {
  LastTransactions(DateTime dateTime) : BankEvent(dateTime) {}
  
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }
};

struct FindRegulars : public BankEvent {
  FindRegulars(DateTime dateTime, Date start, Date end) : BankEvent(dateTime), start(start), end(end) {}
  
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Date start;
  Date end;
};

struct FindRepeatedVisits : public BankEvent {
  FindRepeatedVisits(DateTime dateTime, Date dateA, Date dateB) : BankEvent(dateTime), dateA(dateA), dateB(dateB) {}

  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Date dateA;
  Date dateB;
};

struct ClientAppointment : public BankEvent {
  ClientAppointment(DateTime dateTime, FixedString name, Client::GeneralType type)
      : BankEvent(dateTime), name(name), type(type) {}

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
