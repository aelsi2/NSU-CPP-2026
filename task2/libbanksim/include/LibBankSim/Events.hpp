#ifndef __LIBBANKSIM_EVENTS_HPP__
#define __LIBBANKSIM_EVENTS_HPP__

#include <memory>

#include "LibBankSim/Data.hpp"
#include "LibBankSim/Model.hpp"

namespace bank {

namespace events {

struct EndOfEvents;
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
  virtual void visit(EndOfEvents &event) = 0;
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

  virtual void accept(BankEventVisitor &visitor) = 0;
};

struct EndOfEvents : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }
};

struct StartOfDay : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }
};

struct EndOfPeriod : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Period period;
};

struct TelephoneCall : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  FixedString name;
  Integer accountId;
};

struct CreditCardPayment : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct DebitCardPayment : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct OnlineTransfer : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer fromId;
  Integer toId;
  Money amount;
};

struct OnlineSelfTransfer : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer fromId;
  Integer toId;
  Money amount;
};

struct InboundPayment : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
  Currency currency;
};

struct ClientAppointment : public BankEvent {
  void accept(BankEventVisitor &visitor) override { visitor.visit(*this); }

  FixedString name;
  Client::GeneralType type;
  FixedVector<std::shared_ptr<ClientService>, 20> services;
};

struct ClientService {
  virtual void accept(ClientServiceVisitor &visitor) = 0;
};

struct CheckBalance : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
};

struct AccountRequest : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Currency currency;
};

struct CloseAccount : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
};

struct WithdrawFunds : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
};

struct TopUpFunds : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Integer accountId;
  Money amount;
};

struct LoanRequest : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money amount;
  Currency currency;
  Period chargePeriod;
};

struct CreditCardRequest : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money amount;
  Currency currency;
  Period chargePeriod;
};

struct CreditCardReceive : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money amount;
  Currency currency;
  Period chargePeriod;
};

struct DepositRequest : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money amount;
  Currency currency;
  Deposit::ActivePeriod activePeriod;
  Period payoutPeriod;
};

struct DebitCardRequest : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Currency currency;
  Deposit::PayoutType payoutType;
  Period payoutPeriod;
};

struct DebitCardReceive : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Currency currency;
  Deposit::PayoutType payoutType;
  Period payoutPeriod;
};

struct CurrencyExchange : public ClientService {
  void accept(ClientServiceVisitor &visitor) override { visitor.visit(*this); }

  Money fromAmount;
  Currency fromCurrency;
  Currency toCurrency;
};

}  // namespace events
}  // namespace bank

#endif  // __LIBBANKSIM_EVENTS_HPP__
