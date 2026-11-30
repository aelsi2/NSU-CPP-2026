#include "LibBankSim/Bank.hpp"

#include "LibBankSim/AccountDatabase.hpp"
using namespace bank;

namespace {
bool isWorkingHours(DateTime dateTime) {
  dateTime = dateTime.normalize();
  return dateTime.time.hour >= 8 && dateTime.time.hour < 19;
}
}  // namespace

void Bank::visit(events::EndOfEvents &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::StartOfDay &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::EndOfPeriod &event) {
  simulateUntil(event.dateTime);
  database.beginNewPeriod(event.dateTime, event.period);
}

void Bank::visit(events::TelephoneCall &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::CreditCardPayment &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::DebitCardPayment &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::OnlineTransfer &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::OnlineSelfTransfer &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::InboundPayment &event) {
  simulateUntil(event.dateTime);
  if (!database.checkAccountExists(event.accountId)) {
    eventLog.errAccountDoesNotExist();
    return;
  }
  Money newBalance = 0.0;
  TopUpResult result = database.topUp(current, event.accountId, event.amount, event.currency, false, newBalance);
  if (result != TopUpResult::OK) {
    eventLog.errOnlineInbound(result);
  } else {
    eventLog.onlineInbound(current, event.accountId);
  }
}

void Bank::visit(events::ClientAppointment &event) {
  simulateUntil(event.dateTime);
  if (!isWorkingHours(event.dateTime)) {
    eventLog.errBankIsClosed();
    return;
  }
  clientQueue.push_back(event);
}

void Bank::simulateUntil(DateTime dateTime) {
  while (current < dateTime) {
  }
}
