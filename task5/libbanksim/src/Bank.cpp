#include "LibBankSim/Bank.hpp"

#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Analytics.hpp"
#include "LibBankSim/Coeffs.hpp"
#include "LibBankSim/Events.hpp"
#include "LibBankSim/Model.hpp"

using namespace bank;

namespace {

bool isWorkingHours(DateTime dateTime) {
  dateTime = dateTime.normalize();
  return dateTime.time.hour >= 8 && dateTime.time.hour < 19;
}

}  // namespace

class Bank::ClientServiceHandler : public events::ClientServiceVisitor {
 public:
  ClientServiceHandler(Bank &bank, DateTime eventTime, Integer clientId)
      : bank(bank), eventTime(eventTime), clientId(clientId) {}

  void handle(events::ClientService &service) { service.accept(*this); }

 private:
  void visit(events::CheckBalance &event) override {
    const Account *account = checkAccountOwnedAndValid(event.accountId);
    if (!account) {
      return;
    }
    bank.eventLog.checkBalance(eventTime, event.accountId, account->getCurrentBalance());
    bank.reportOperation(eventTime, clientId, analytics::OperationType::CheckBalance);
  }

  void visit(events::AccountRequest &event) override {
    Integer accountId = 0;
    Money accountBalance = 0.0;
    OpenResult result = bank.database.openAccount(eventTime, clientId, event, accountId, accountBalance);
    if (result == OpenResult::OK) {
      bank.eventLog.accountCreated(eventTime, accountId, accountBalance);
      bank.reportOperation(eventTime, clientId, analytics::OperationType::AccountRequest);
    } else {
      bank.eventLog.errOpenAccount(result);
    }
  }

  void visit(events::CloseAccount &event) override {
    if (!checkAccountOwnedAndValid(event.accountId)) {
      return;
    }
    Money outBalance = 0.0;
    CloseResult result = bank.database.closeAccount(eventTime, event.accountId, outBalance);
    if (result == CloseResult::OK) {
      bank.eventLog.accountClosed(eventTime, event.accountId, outBalance);
      bank.reportOperation(eventTime, clientId, analytics::OperationType::CloseAccount);
    } else {
      bank.eventLog.errClose(result);
    }
  }

  void visit(events::WithdrawFunds &event) override {
    if (!checkAccountOwnedAndValid(event.accountId)) {
      return;
    }
    Money outBalance = 0.0;
    WithdrawResult result = bank.database.withdraw(eventTime, event.accountId, event.amount, true, outBalance);
    if (result == WithdrawResult::OK) {
      bank.eventLog.fundsWithdrawn(eventTime, event.accountId, outBalance);
      bank.reportOperation(eventTime, clientId, analytics::OperationType::WithdrawFunds);
    } else {
      bank.eventLog.errWithdraw(result);
    }
  }

  void visit(events::TopUpFunds &event) override {
    if (!checkAccountOwnedAndValid(event.accountId)) {
      return;
    }
    Money outBalance = 0.0;
    TopUpResult result = bank.database.topUp(eventTime, event.accountId, event.amount, true, outBalance);
    if (result == TopUpResult::OK) {
      bank.eventLog.fundsCredited(eventTime, event.accountId, outBalance);
      bank.reportOperation(eventTime, clientId, analytics::OperationType::TopUpFunds);
    } else {
      bank.eventLog.errTopUp(result);
    }
  }

  void visit(events::LoanRequest &event) override {
    Integer accountId = 0;
    OpenResult result = bank.database.openLoan(eventTime, clientId, event, accountId);
    if (result == OpenResult::OK) {
      bank.eventLog.loanApproved(eventTime, accountId);
      bank.reportOperation(eventTime, clientId, analytics::OperationType::LoanRequest);
    } else {
      bank.eventLog.errOpenLoan(result);
    }
  }

  void visit(events::CreditCardRequest &event) override {
    bank.creditCardRequests.push_back({
        .clientId = clientId,
        .dateTime = eventTime,
        .request = event,
    });
    bank.reportOperation(eventTime, clientId, analytics::OperationType::CreditCardRequest);
  }

  void visit(events::CreditCardReceive &event) override {
    events::CreditCardRequest receiveRequest(event.amount, event.currency, event.chargePeriod);
    for (std::size_t index = bank.creditCardRequests.size(); index-- > 0;) {
      ClientCreditCardRequest &request = bank.creditCardRequests[index];
      if (request.request != receiveRequest) {
        continue;
      }
      if (eventTime.date < request.dateTime.date + 3) {
        bank.eventLog.errCreditCardTooEarly();
        return;
      }
      if (eventTime.date > request.dateTime.date + 30) {
        bank.eventLog.errCreditCardTooLate();
        return;
      }
      Integer accountId = 0;
      Money balance = 0.0;
      OpenResult result = bank.database.openCreditCard(eventTime, clientId, receiveRequest, accountId, balance);
      if (result == OpenResult::OK) {
        bank.eventLog.creditCardApproved(eventTime, accountId, balance);
        bank.reportOperation(eventTime, clientId, analytics::OperationType::CreditCardReceive);
      } else {
        bank.eventLog.errOpenCreditCard(result);
      }
      bank.creditCardRequests.remove(index);
      return;
    }
    bank.eventLog.errAccountDoesNotExist();
  }

  void visit(events::DepositRequest &event) override {
    Integer accountId = 0;
    OpenResult result = bank.database.openDeposit(eventTime, clientId, event, accountId);
    if (result == OpenResult::OK) {
      bank.eventLog.depositApproved(eventTime, accountId);
      bank.reportOperation(eventTime, clientId, analytics::OperationType::DepositRequest);
    } else {
      bank.eventLog.errOpenDeposit(result);
    }
  }

  void visit(events::DebitCardRequest &event) override {
    bank.debitCardRequests.push_back({
        .clientId = clientId,
        .dateTime = eventTime,
        .request = event,
    });
    bank.reportOperation(eventTime, clientId, analytics::OperationType::DebitCardRequest);
  }

  void visit(events::DebitCardReceive &event) override {
    events::DebitCardRequest receiveRequest(event.currency, event.payoutType, event.payoutPeriod);
    for (std::size_t index = bank.debitCardRequests.size(); index-- > 0;) {
      ClientDebitCardRequest &request = bank.debitCardRequests[index];
      if (request.request != receiveRequest) {
        continue;
      }
      if (eventTime.date < request.dateTime.date + 5) {
        bank.eventLog.errDebitCardTooEarly();
        return;
      }
      if (eventTime.date > request.dateTime.date + 15) {
        bank.eventLog.errDebitCardTooLate();
        return;
      }
      Integer accountId = 0;
      Money balance = 0.0;
      OpenResult result = bank.database.openDebitCard(eventTime, clientId, receiveRequest, accountId, balance);
      if (result == OpenResult::OK) {
        bank.eventLog.debitCardApproved(eventTime, accountId);
        bank.reportOperation(eventTime, clientId, analytics::OperationType::DebitCardReceive);
      } else {
        bank.eventLog.errOpenDebitCard(result);
      }
      bank.debitCardRequests.remove(index);
      return;
    }
    bank.eventLog.errAccountDoesNotExist();
  }

  void visit(events::CurrencyExchange &event) override {
    Money toAmount = 0.0;
    ExchangeResult result =
        bank.database.exchangeCurrency(eventTime, event.fromAmount, event.fromCurrency, event.toCurrency, toAmount);
    if (result == ExchangeResult::OK) {
      bank.eventLog.currencyExchange(eventTime, toAmount);
      bank.reportOperation(eventTime, clientId, analytics::OperationType::CurrencyExchange);
    } else {
      bank.eventLog.errExchange(result);
    }
  }

  const Account *checkAccountOwnedAndValid(Integer accountId) {
    const Account *account = bank.database.getAccount(accountId);
    if (!account) {
      bank.eventLog.errAccountDoesNotExist();
      return nullptr;
    }
    if (!account->getIsValid()) {
      bank.eventLog.errAccountIsClosed();
      return nullptr;
    }
    if (!bank.database.checkOwnership(clientId, accountId)) {
      bank.eventLog.errAccessDenied();
      return nullptr;
    }
    return account;
  }

  Bank &bank;
  DateTime eventTime;
  Integer clientId;
};

void Bank::visit(events::StartOfDay &event) { simulateUntil(event.dateTime); }

void Bank::visit(events::EndOfPeriod &event) {
  simulateUntil(event.dateTime);

  switch (database.beginNewPeriod(event.dateTime, event.period)) {
    case PeriodResult::OK:
      break;
    case PeriodResult::ClientDefault:
      eventLog.clientDefaulted();
      exit(EXIT_FAILURE);
    case PeriodResult::BankDefault:
      eventLog.bankDefaulted();
      exit(EXIT_FAILURE);
  }

  if (event.period == Period::Day) {
    for (std::size_t index = 0; index < employees.size(); index++) {
      EmployeeState &employee = employees[index];
      employee.collectDailyStats(event.dateTime, eventLog);
    }
  } else if (event.period == Period::Year) {
    for (std::size_t index = 0; index < employees.size(); index++) {
      EmployeeState &employee = employees[index];
      employee.collectYearlyStats(event.dateTime, eventLog);
    }
  }
}

void Bank::visit(events::TelephoneCall &event) {
  simulateUntil(event.dateTime);
  if (!isWorkingHours(event.dateTime)) {
    eventLog.errBankIsClosed();
    return;
  }
  for (std::size_t index = 0; index < employees.size(); index++) {
    EmployeeState &employee = employees[index];
    if (employee.trySchedule(event.dateTime, event)) {
      break;
    }
  }
}

void Bank::visit(events::CreditCardPayment &event) {
  simulateUntil(event.dateTime);
  const Account *account = database.getAccount(event.accountId);
  if (!account || account->type != Account::Type::Credit) {
    eventLog.errOnlineAccountDoesNotExist();
    return;
  }
  Money balance = 0.0;
  WithdrawResult result =
      database.withdraw(event.dateTime, event.accountId, event.amount, event.currency, false, balance);
  if (result == WithdrawResult::OK) {
    eventLog.onlineCreditPayment(event.dateTime, event.accountId, balance);
  } else {
    eventLog.errOnlinePayment(result);
  }
}

void Bank::visit(events::DebitCardPayment &event) {
  simulateUntil(event.dateTime);
  const Account *account = database.getAccount(event.accountId);
  if (!account || account->type != Account::Type::Debit) {
    eventLog.errOnlineAccountDoesNotExist();
    return;
  }
  Money balance = 0.0;
  WithdrawResult result =
      database.withdraw(event.dateTime, event.accountId, event.amount, event.currency, false, balance);
  if (result == WithdrawResult::OK) {
    eventLog.onlineDebitPayment(event.dateTime, event.accountId, balance);
  } else {
    eventLog.errOnlinePayment(result);
  }
}

void Bank::visit(events::OnlineTransfer &event) {
  simulateUntil(event.dateTime);
  if (!database.getAccount(event.fromId) || !database.getAccount(event.toId)) {
    eventLog.errOnlineAccountDoesNotExist();
    return;
  }
  TransferResult result = database.transfer(event.dateTime, event.fromId, event.toId, event.amount, true);
  if (result == TransferResult::OK) {
    eventLog.onlineTransfer(event.dateTime, event.fromId, event.toId);
  } else {
    eventLog.errOnlineTransfer(result);
  }
}

void Bank::visit(events::OnlineSelfTransfer &event) {
  simulateUntil(event.dateTime);
  if (!database.getAccount(event.fromId) || !database.getAccount(event.toId)) {
    eventLog.errOnlineAccountDoesNotExist();
    return;
  }
  std::optional<Integer> fromOwnerId = database.getOwner(event.fromId);
  std::optional<Integer> toOwnerId = database.getOwner(event.toId);
  if (fromOwnerId != toOwnerId) {
    eventLog.errOnlineAccessDenied();
    return;
  }
  TransferResult result = database.transfer(event.dateTime, event.fromId, event.toId, event.amount, false);
  if (result == TransferResult::OK) {
    eventLog.onlineSelfTransfer(event.dateTime, event.fromId, event.toId);
  } else {
    eventLog.errOnlineTransfer(result);
  }
}

void Bank::visit(events::InboundPayment &event) {
  simulateUntil(event.dateTime);
  if (!database.getAccount(event.accountId)) {
    eventLog.errOnlineAccountDoesNotExist();
    return;
  }
  Money newBalance = 0.0;
  TopUpResult result = database.topUp(current, event.accountId, event.amount, false, newBalance);
  if (result == TopUpResult::OK) {
    eventLog.onlineInbound(current, event.accountId);
  } else {
    eventLog.errOnlineInbound(result);
  }
}

void Bank::visit(events::ClientAppointment &event) {
  simulateUntil(event.dateTime);
  if (!isWorkingHours(event.dateTime)) {
    eventLog.errBankIsClosed();
    return;
  }
  const Client *client = database.getClient(event.name, event.type);
  clientQueue.push_back(ClientInQueue{
      .clientId = client ? client->uid : 0,
      .type = client ? std::optional<Client::Type>(client->type) : std::nullopt,
      .event = event,
  });
}

void Bank::visit(events::ClientActivityReport &event) {
  simulateUntil(event.dateTime);
  analyst.printActivity(event.clientId, event.start, event.end);
}

void Bank::visit(events::FindTransaction &event) {
  simulateUntil(event.dateTime);
  analyst.printTransactions(event.dateTime.date, event.criterion, event.amount);
}

void Bank::visit(events::LastTransactions &event) {
  simulateUntil(event.dateTime);
  analyst.printLastTransactions(10);
}

void Bank::visit(events::FindRegulars &event) {
  simulateUntil(event.dateTime);
  analyst.printRegularClients(event.start, event.end);
}

void Bank::visit(events::FindRepeatedVisits &event) {
  simulateUntil(event.dateTime);
  analyst.printRepeatedVisits(event.dateA, event.dateB);
}

void Bank::reportOperation(DateTime dateTime, Integer clientId, analytics::OperationType opType) {
  auto &activity = activitySet[analytics::ClientActivity::Key{dateTime.date, clientId}];
  activity.operations.insert(analytics::ClientOperation{dateTime.time, opType});
}

std::optional<DateTime> Bank::EmployeeState::getNextTime() const {
  if (currentClient || currentCall) {
    return nextTime;
  } else {
    return std::nullopt;
  }
}

bool Bank::EmployeeState::isBusy() const { return currentClient || currentCall; }

bool Bank::EmployeeState::trySchedule(DateTime dateTime, ClientInQueue &client) {
  if (client.event.services.size() == 0) {
    // If for some reason we get an empty appointment,
    // pretend that we took it and throw it away.
    return true;
  }

  if (isBusy()) {
    return false;
  }

  EmployeeTimeInfo timeInfo(client.type, *client.event.services[0]);
  if (timeInfo.getEmployeeType() != type) {
    return false;
  }

  if (!client.type) {
    // If we accepted this client and the client is not registered,
    // then they have to be requesting a new account or a debit card,
    // so we need to do a new client registration.
    currentClient = client;
    nextTime = dateTime + Time::minutes(15);
    return true;
  }

  currentClient = client;
  nextTime = dateTime + timeInfo.getServiceTime();
  return true;
}

bool Bank::EmployeeState::trySchedule(DateTime dateTime, events::TelephoneCall &client) {
  if (type != EmployeeInfo::Type::ClientManager) {
    return false;
  }
  if (isBusy()) {
    return false;
  }

  currentCall = client;
  nextTime = dateTime + Time::minutes(5);
  return true;
}

DateTime Bank::EmployeeState::work(Bank &bank) {
  DateTime result = nextTime;
  if (currentCall) {
    handlePhone(bank);
  }
  if (currentClient) {
    handleClient(bank);
  }
  clientsServedToday++;
  clientsServedThisYear++;
  return result;
}

void Bank::EmployeeState::handlePhone(Bank &bank) {
  events::TelephoneCall call = *currentCall;
  currentCall = std::nullopt;

  // Phone calls don't specify the client type.
  Client *client = bank.database.getClient(call.name, Client::GeneralType::Individual);
  if (!client) {
    client = bank.database.getClient(call.name, Client::GeneralType::LegalEntity);
  }
  if (!client) {
    bank.eventLog.errServiceNotAvailable();
    return;
  }

  const Account *account = bank.database.getAccount(call.accountId);
  if (!account) {
    bank.eventLog.errTelephoneAccountDoesNotExist();
    return;
  }
  if (!bank.database.checkOwnership(client->uid, call.accountId)) {
    bank.eventLog.errTelephoneAccessDenied();
    return;
  }
  bank.eventLog.telephoneBalance(nextTime, account->uid, account->getCurrentBalance());
}

void Bank::EmployeeState::handleClient(Bank &bank) {
  ClientInQueue client = *currentClient;
  currentClient = std::nullopt;
  if (!client.type) {
    Client &registered = bank.database.registerClient(client.event.name, Client::fromGeneral(client.event.type));
    client.clientId = registered.uid;
    client.type = registered.type;
    trySchedule(nextTime, client);
    return;
  }

  if (!client.event.services.size()) {
    return;
  }
  ClientServiceHandler serviceHandler(bank, nextTime, client.clientId);
  serviceHandler.handle(*client.event.services.front());
  client.event.services.pop_front();

  if (!client.event.services.size()) {
    return;
  }

  if (trySchedule(nextTime, client)) {
    return;
  }
  bank.clientQueue.push_back(client);
}

void Bank::EmployeeState::collectDailyStats(DateTime dateTime, EventLog &eventLog) {
  eventLog.employeeStats(dateTime, type, uid, clientsServedToday);
  clientsServedToday = 0;
}

void Bank::EmployeeState::collectYearlyStats(DateTime dateTime, EventLog &eventLog) {
  eventLog.employeeStats(dateTime, type, uid, clientsServedThisYear);
  clientsServedThisYear = 0;
}

void Bank::simulateUntil(DateTime targetTime) {
  while (current < targetTime) {
    if (isWorkingHours(current)) {
      // Filter unavailable services for clients
      for (std::size_t index = clientQueue.size(); index-- > 0;) {
        ClientInQueue &client = clientQueue[index];
        while (client.event.services.size()) {
          EmployeeTimeInfo timeInfo(client.type, *client.event.services.front());
          if (!timeInfo.getEmployeeType()) {
            client.event.services.pop_front();
            eventLog.errServiceNotAvailable();
          } else {
            break;
          }
        }
        if (!client.event.services.size()) {
          clientQueue.remove(index);
        }
      }

      // Try to schedule new work for all employees.
      for (std::size_t employeeIndex = 0; employeeIndex < employees.size() && isWorkingHours(current);
           employeeIndex++) {
        EmployeeState &employee = employees[employeeIndex];
        if (employee.isBusy()) {
          continue;
        }
        for (std::size_t clientIndex = 0; clientIndex < clientQueue.size(); clientIndex++) {
          ClientInQueue &client = clientQueue[clientIndex];
          if (employee.trySchedule(current, client)) {
            clientQueue.remove(clientIndex);
            break;
          }
        }
      }
    } else {
      // Kick out all clients if the bank is closing.
      for (std::size_t i = 0; i < clientQueue.size(); i++) {
        eventLog.errBankIsClosing();
      }
      clientQueue.clear();
    }

    // Find the employee that will finish their work next.
    DateTime minTime = targetTime;
    for (std::size_t index = 0; index < employees.size(); index++) {
      EmployeeState &employee = employees[index];
      auto nextTime = employee.getNextTime();
      if (nextTime && *nextTime < minTime) {
        minTime = *nextTime;
      }
    }

    current = minTime;

    // Make employees catch up to the clock.
    for (std::size_t index = 0; index < employees.size(); index++) {
      EmployeeState &employee = employees[index];
      auto nextTime = employee.getNextTime();
      if (nextTime && *nextTime <= current) {
        employee.work(*this);
      }
    }
  }
}

void Bank::addEmployees(const EmployeeInfo &info) {
  for (Integer i = 0; i < info.count; i++) {
    switch (info.type) {
      case EmployeeInfo::Type::ClientManager:
        employees.push_back(EmployeeState(++employeeCounts.clientManagers, info.type));
        break;
      case EmployeeInfo::Type::CashDesk:
        employees.push_back(EmployeeState(++employeeCounts.cashDesks, info.type));
        break;
      case EmployeeInfo::Type::CurrencyExchange:
        employees.push_back(EmployeeState(++employeeCounts.currencyExchanges, info.type));
        break;
      case EmployeeInfo::Type::VipClientManager:
        employees.push_back(EmployeeState(++employeeCounts.vipClientManagers, info.type));
        break;
    }
  }
}
