#ifndef __LIBBANKSIM_EVENTLOG_HPP__
#define __LIBBANKSIM_EVENTLOG_HPP__

#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Analytics.hpp"
#include "LibBankSim/Data.hpp"
#include "LibBankSim/Model.hpp"
namespace bank {

class EventLog {
 public:
  virtual void checkBalance(DateTime dateTime, Integer accountId, Money balance) = 0;
  virtual void accountCreated(DateTime dateTime, Integer accountId, Money balance) = 0;
  virtual void accountClosed(DateTime dateTime, Integer accountId, Money returnedMoney) = 0;
  virtual void fundsWithdrawn(DateTime dateTime, Integer accountId, Money balance) = 0;
  virtual void fundsCredited(DateTime dateTime, Integer accountId, Money balance) = 0;
  virtual void loanApproved(DateTime dateTime, Integer accountId) = 0;
  virtual void creditCardAppReceived(DateTime dateTime) = 0;
  virtual void creditCardApproved(DateTime dateTime, Integer accountId, Money balance) = 0;
  virtual void depositApproved(DateTime dateTime, Integer accountId) = 0;
  virtual void debitCardAppReceived(DateTime dateTime) = 0;
  virtual void debitCardApproved(DateTime dateTime, Integer accountId) = 0;
  virtual void currencyExchange(DateTime dateTime, Money boughtAmount) = 0;

  virtual void telephoneBalance(DateTime dateTime, Integer accountId, Money balance) = 0;

  virtual void onlineCreditPayment(DateTime dateTime, Integer accountId, Money balance) = 0;
  virtual void onlineDebitPayment(DateTime dateTime, Integer accountId, Money balance) = 0;
  virtual void onlineSelfTransfer(DateTime dateTime, Integer fromId, Integer toId) = 0;
  virtual void onlineTransfer(DateTime dateTime, Integer fromId, Integer toId) = 0;
  virtual void onlineInbound(DateTime dateTime, Integer accountId) = 0;

  virtual void employeeStats(DateTime dateTime, EmployeeInfo::Type type, Integer index, Integer servicedClients) = 0;

  virtual void errBankIsClosed() = 0;
  virtual void errBankIsClosing(bool serviceInProgress = false) = 0;

  virtual void errWrongOperationNewClient() = 0;
  virtual void errServiceNotAvailable() = 0;
  virtual void errAccountDoesNotExist() = 0;
  virtual void errAccountIsClosed() = 0;
  virtual void errAccessDenied() = 0;

  virtual void errOpenAccount(OpenResult result) = 0;
  virtual void errOpenLoan(OpenResult result) = 0;
  virtual void errOpenCreditCard(OpenResult result) = 0;
  virtual void errOpenDeposit(OpenResult result) = 0;
  virtual void errOpenDebitCard(OpenResult result) = 0;
  virtual void errClose(CloseResult result) = 0;

  virtual void errCreditCardTooEarly() = 0;
  virtual void errDebitCardTooEarly() = 0;
  virtual void errCreditCardTooLate() = 0;
  virtual void errDebitCardTooLate() = 0;

  virtual void errWithdraw(WithdrawResult result) = 0;
  virtual void errTopUp(TopUpResult result) = 0;

  virtual void errExchange(ExchangeResult result) = 0;

  virtual void errTelephoneAccountDoesNotExist() = 0;
  virtual void errTelephoneAccessDenied() = 0;

  virtual void errOnlineAccountDoesNotExist() = 0;
  virtual void errOnlineAccessDenied() = 0;
  virtual void errOnlinePayment(WithdrawResult result) = 0;
  virtual void errOnlineTransfer(TransferResult result) = 0;
  virtual void errOnlineInbound(TopUpResult result) = 0;

  virtual void clientDefaulted() = 0;
  virtual void bankDefaulted() = 0;
  
  virtual void analyticsClientActivity(Date date, const analytics::ClientActivity &clientActivity) = 0;
  virtual void analyticsTransaction(const analytics::Transaction &transaction) = 0;
  virtual void analyticsTransactionAmount(const analytics::Transaction &transaction) = 0;
  virtual void analyticsregularClient(const FixedString &name, Integer visitCount) = 0;
  virtual void analyticsrepeatedClient(const FixedString &name) = 0;
};

}  // namespace bank

#endif  // __LIBBANKSIM_EVENTLOG_HPP__
