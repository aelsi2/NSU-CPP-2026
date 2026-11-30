#ifndef __LIBBANKSIM_BANK_HPP__
#define __LIBBANKSIM_BANK_HPP__

#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Data.hpp"
#include "LibBankSim/EventLog.hpp"
#include "LibBankSim/Events.hpp"
#include "LibBankSim/Model.hpp"

namespace bank {

class Bank : public events::BankEventVisitor {
 public:
  Bank(AccountDatabase &database, EventLog &eventLog) : eventLog(eventLog), database(database) {}

 private:
  struct EmployeeState {
    EmployeeInfo::Type type;
    events::ClientAppointment currentClient;
    DateTime nextTime;
  };

  void visit(events::EndOfEvents &event) override;
  void visit(events::StartOfDay &event) override;
  void visit(events::EndOfPeriod &event) override;
  void visit(events::TelephoneCall &event) override;
  void visit(events::CreditCardPayment &event) override;
  void visit(events::DebitCardPayment &event) override;
  void visit(events::OnlineTransfer &event) override;
  void visit(events::OnlineSelfTransfer &event) override;
  void visit(events::InboundPayment &event) override;
  void visit(events::ClientAppointment &event) override;

  void simulateUntil(DateTime dateTime);

  DateTime current;

  FixedVector<events::ClientAppointment, 100> clientQueue;
  FixedVector<events::CreditCardRequest, 1000> creditCardRequests;
  FixedVector<events::DebitCardRequest, 1000> debitCardRequests;

  EventLog &eventLog;
  AccountDatabase &database;
};

}  // namespace bank

#endif  // __LIBBANKSIM_BANK_HPP__
