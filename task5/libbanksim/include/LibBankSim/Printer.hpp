#ifndef __LIBBANKSIM_PRINTER_HPP__
#define __LIBBANKSIM_PRINTER_HPP__

#include "LibBankSim/Data.hpp"
#include "LibBankSim/EventLog.hpp"
#include "LibBankSim/TransactionLog.hpp"

namespace bank {

class StderrTransactionLog : public TransactionLog {
 public:
  void printTransfer(DateTime, Integer, Integer, Money) override;
  void printWithdraw(DateTime, Integer, Money) override;
  void printDeposit(DateTime, Integer, Money) override;

  static StderrTransactionLog instance;
};

class StdoutEventLog : public EventLog {
 public:
  void checkBalance(DateTime dateTime, Integer accountId, Money balance) override;
  void accountCreated(DateTime dateTime, Integer accountId, Money balance) override;
  void accountClosed(DateTime dateTime, Integer accountId, Money returnedMoney) override;
  void fundsWithdrawn(DateTime dateTime, Integer accountId, Money balance) override;
  void fundsCredited(DateTime dateTime, Integer accountId, Money balance) override;
  void loanApproved(DateTime dateTime, Integer accountId) override;
  void creditCardAppReceived(DateTime dateTime) override;
  void creditCardApproved(DateTime dateTime, Integer accountId, Money balance) override;
  void depositApproved(DateTime dateTime, Integer accountId) override;
  void debitCardAppReceived(DateTime dateTime) override;
  void debitCardApproved(DateTime dateTime, Integer accountId) override;
  void currencyExchange(DateTime dateTime, Money boughtAmount) override;
  void telephoneBalance(DateTime dateTime, Integer accountId, Money balance) override;
  void onlineCreditPayment(DateTime dateTime, Integer accountId, Money balance) override;
  void onlineDebitPayment(DateTime dateTime, Integer accountId, Money balance) override;
  void onlineSelfTransfer(DateTime dateTime, Integer fromId, Integer toId) override;
  void onlineTransfer(DateTime dateTime, Integer fromId, Integer toId) override;
  void onlineInbound(DateTime dateTime, Integer accountId) override;

  void employeeStats(DateTime dateTime, EmployeeInfo::Type type, Integer index, Integer servicedClients) override;

  void errBankIsClosed() override;
  void errBankIsClosing(bool serviceInProgress) override;

  void errWrongOperationNewClient() override;
  void errServiceNotAvailable() override;
  void errAccountDoesNotExist() override;
  void errAccountIsClosed() override;
  void errAccessDenied() override;

  void errOpenAccount(OpenResult result) override;
  void errOpenLoan(OpenResult result) override;
  void errOpenCreditCard(OpenResult result) override;
  void errOpenDeposit(OpenResult result) override;
  void errOpenDebitCard(OpenResult result) override;
  void errClose(CloseResult result) override;

  void errCreditCardTooEarly() override;
  void errDebitCardTooEarly() override;
  void errCreditCardTooLate() override;
  void errDebitCardTooLate() override;

  void errWithdraw(WithdrawResult result) override;
  void errTopUp(TopUpResult result) override;

  void errExchange(ExchangeResult result) override;

  void errTelephoneAccountDoesNotExist() override;
  void errTelephoneAccessDenied() override;

  void errOnlineAccountDoesNotExist() override;
  void errOnlineAccessDenied() override;
  void errOnlinePayment(WithdrawResult result) override;
  void errOnlineTransfer(TransferResult result) override;
  void errOnlineInbound(TopUpResult result) override;

  void clientDefaulted() override;
  void bankDefaulted() override;
  
  void analyticsClientActivity(Date date, const analytics::ClientActivity &clientActivity) override;
  void analyticsTransaction(const analytics::Transaction &transaction) override;
  void analyticsTransactionAmount(const analytics::Transaction &transaction) override;
  void analyticsregularClient(const FixedString &name, Integer visitCount) override;
  void analyticsrepeatedClient(const FixedString &name) override;

  static StdoutEventLog instance;
};

}  // namespace bank

#endif  // __LIBBANKSIM_PRINTER_HPP__
