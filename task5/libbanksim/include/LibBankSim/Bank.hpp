#ifndef __LIBBANKSIM_BANK_HPP__
#define __LIBBANKSIM_BANK_HPP__

#include <optional>

#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Analyst.hpp"
#include "LibBankSim/Analytics.hpp"
#include "LibBankSim/Data.hpp"
#include "LibBankSim/EventLog.hpp"
#include "LibBankSim/Events.hpp"
#include "LibBankSim/Model.hpp"

namespace bank {

class Bank : public events::BankEventVisitor {
 public:
  Bank(analytics::ClientActivitySet &activitySet, analytics::TransactionSet &transactionSet, AccountDatabase &database,
       EventLog &eventLog)
      : activitySet(activitySet),
        transactionSet(transactionSet),
        analyst(activitySet, transactionSet, database, eventLog),
        eventLog(eventLog),
        database(database) {}

  void addEmployees(const EmployeeInfo &info);

 private:
  struct ClientInQueue {
    Integer clientId;
    std::optional<Client::Type> type;
    events::ClientAppointment event;
  };

  struct ClientCreditCardRequest {
    Integer clientId;
    DateTime dateTime;
    events::CreditCardRequest request;
  };

  struct ClientDebitCardRequest {
    Integer clientId;
    DateTime dateTime;
    events::DebitCardRequest request;
  };

  class ClientServiceHandler;

  struct EmployeeState {
    EmployeeState(Integer uid, EmployeeInfo::Type type)
        : uid(uid),
          type(type),
          currentClient(std::nullopt),
          currentCall(std::nullopt),
          nextTime(DateTime::zero()),
          clientsServedToday(0),
          clientsServedThisYear(0) {}

    bool isBusy() const;
    std::optional<DateTime> getNextTime() const;

    bool trySchedule(DateTime dateTime, Bank::ClientInQueue &client);
    bool trySchedule(DateTime dateTime, events::TelephoneCall &call);
    DateTime work(Bank &bank);

    void collectDailyStats(DateTime dateTime, EventLog &eventLog);
    void collectYearlyStats(DateTime dateTime, EventLog &eventLog);

   private:
    void handlePhone(Bank &bank);
    void handleClient(Bank &bank);

    Integer uid;
    EmployeeInfo::Type type;
    std::optional<Bank::ClientInQueue> currentClient;
    std::optional<events::TelephoneCall> currentCall;
    DateTime nextTime;
    Integer clientsServedToday;
    Integer clientsServedThisYear;
  };

  void visit(events::StartOfDay &event) override;
  void visit(events::EndOfPeriod &event) override;
  void visit(events::TelephoneCall &event) override;
  void visit(events::CreditCardPayment &event) override;
  void visit(events::DebitCardPayment &event) override;
  void visit(events::OnlineTransfer &event) override;
  void visit(events::OnlineSelfTransfer &event) override;
  void visit(events::InboundPayment &event) override;
  void visit(events::ClientAppointment &event) override;

  void visit(events::ClientActivityReport &) override;
  void visit(events::FindTransaction &) override;
  void visit(events::LastTransactions &) override;
  void visit(events::FindRegulars &) override;
  void visit(events::FindRepeatedVisits &) override;

  void simulateUntil(DateTime dateTime);

  void reportOperation(DateTime dateTime, Integer clientId, analytics::OperationType);

  DateTime current;

  FixedVector<ClientInQueue, 100> clientQueue;
  FixedVector<ClientCreditCardRequest, 1000> creditCardRequests;
  FixedVector<ClientDebitCardRequest, 1000> debitCardRequests;
  FixedVector<EmployeeState, 50> employees;

  struct {
    Integer clientManagers;
    Integer cashDesks;
    Integer currencyExchanges;
    Integer vipClientManagers;
  } employeeCounts = {};

  analytics::ClientActivitySet &activitySet;
  analytics::TransactionSet &transactionSet;
  analytics::Analyst analyst;

  EventLog &eventLog;
  AccountDatabase &database;
};

}  // namespace bank

#endif  // __LIBBANKSIM_BANK_HPP__
