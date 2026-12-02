#include <LibBankSim/Printer.hpp>
#include <cstdio>

#include "LibBankSim/Analytics.hpp"

using namespace bank;

#define F_DATE "%u"
#define F_TIMEONLY "%02u:%02u"
#define F_TIME "%u # %02u:%02u"
#define F_UID "%llu"
#define F_INT "%llu"
#define F_MONEY "%lli.%03u"
#define F_STR "%s"

#define timeOnlyFormat(time) (time).hour, (time).minute
#define timeFormat(dateTime) (dateTime).date, (dateTime).time.hour, (dateTime).time.minute
#define moneyFormat(money) moneyInt(money), moneyFrac(money)

StderrTransactionLog StderrTransactionLog::instance;
StdoutEventLog StdoutEventLog::instance;

void StderrTransactionLog::printWithdraw(DateTime dateTime, Integer from, Money amount) {
  std::fprintf(stderr, F_TIME " # " F_UID " -> # " F_MONEY "\n", timeFormat(dateTime), from, moneyFormat(amount));
}

void StderrTransactionLog::printDeposit(DateTime dateTime, Integer to, Money amount) {
  std::fprintf(stderr, F_TIME " # -> " F_UID " # " F_MONEY "\n", timeFormat(dateTime), to, moneyFormat(amount));
}

void StderrTransactionLog::printTransfer(DateTime dateTime, Integer from, Integer to, Money amount) {
  std::fprintf(stderr, F_TIME " # " F_UID " -> " F_UID " # " F_MONEY "\n", timeFormat(dateTime), from, to,
               moneyFormat(amount));
}

void StdoutEventLog::checkBalance(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Balance of " F_UID " # " F_MONEY "\n", timeFormat(dateTime), accountId,
               moneyFormat(balance));
}

void StdoutEventLog::accountCreated(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Account Created " F_UID " # " F_MONEY "\n", timeFormat(dateTime), accountId,
               moneyFormat(balance));
}

void StdoutEventLog::accountClosed(DateTime dateTime, Integer accountId, Money returnedMoney) {
  std::fprintf(stdout, F_TIME " # Account Closed " F_UID " # " F_MONEY "\n", timeFormat(dateTime), accountId,
               moneyFormat(returnedMoney));
}

void StdoutEventLog::fundsWithdrawn(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Funds Withdrawn " F_UID " # " F_MONEY "\n", timeFormat(dateTime), accountId,
               moneyFormat(balance));
}

void StdoutEventLog::fundsCredited(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Funds Credited " F_UID " # " F_MONEY "\n", timeFormat(dateTime), accountId,
               moneyFormat(balance));
}

void StdoutEventLog::loanApproved(DateTime dateTime, Integer accountId) {
  std::fprintf(stdout, F_TIME " # Loan Approved " F_UID "\n", timeFormat(dateTime), accountId);
}

void StdoutEventLog::creditCardAppReceived(DateTime dateTime) {
  std::fprintf(stdout, F_TIME " # Credit Card Application Received\n", timeFormat(dateTime));
}

void StdoutEventLog::creditCardApproved(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Credit Card Approved # " F_UID " # " F_MONEY "\n", timeFormat(dateTime), accountId,
               moneyFormat(balance));
}

void StdoutEventLog::depositApproved(DateTime dateTime, Integer accountId) {
  std::fprintf(stdout, F_TIME " # Deposit Approved " F_UID "\n", timeFormat(dateTime), accountId);
}

void StdoutEventLog::debitCardAppReceived(DateTime dateTime) {
  std::fprintf(stdout, F_TIME " # Debit Card Application Received\n", timeFormat(dateTime));
}

void StdoutEventLog::debitCardApproved(DateTime dateTime, Integer accountId) {
  std::fprintf(stdout, F_TIME " # Debit Card Approved # " F_UID "\n", timeFormat(dateTime), accountId);
}

void StdoutEventLog::currencyExchange(DateTime dateTime, Money boughtAmount) {
  std::fprintf(stdout, F_TIME " # Currency Exchange Performed # " F_MONEY "\n", timeFormat(dateTime),
               moneyFormat(boughtAmount));
}

void StdoutEventLog::telephoneBalance(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Telephone Balance of " F_UID " # " F_MONEY "\n", timeFormat(dateTime), accountId,
               moneyFormat(balance));
}

void StdoutEventLog::onlineCreditPayment(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Online Credit Card Payment Approved " F_UID " # " F_MONEY "\n", timeFormat(dateTime),
               accountId, moneyFormat(balance));
}

void StdoutEventLog::onlineDebitPayment(DateTime dateTime, Integer accountId, Money balance) {
  std::fprintf(stdout, F_TIME " # Online Debit Card Payment Approved " F_UID " # " F_MONEY "\n", timeFormat(dateTime),
               accountId, moneyFormat(balance));
}

void StdoutEventLog::onlineSelfTransfer(DateTime dateTime, Integer fromId, Integer toId) {
  std::fprintf(stdout, F_TIME " # Online Transfer Between My Accounts Approved " F_UID " -> " F_UID "\n",
               timeFormat(dateTime), fromId, toId);
}

void StdoutEventLog::onlineTransfer(DateTime dateTime, Integer fromId, Integer toId) {
  std::fprintf(stdout, F_TIME " # Online Transfer Approved " F_UID " -> " F_UID "\n", timeFormat(dateTime), fromId,
               toId);
}

void StdoutEventLog::onlineInbound(DateTime dateTime, Integer accountId) {
  std::fprintf(stdout, F_TIME " # Online Inbound Transfer Approved " F_UID "\n", timeFormat(dateTime), accountId);
}

void StdoutEventLog::employeeStats(DateTime dateTime, EmployeeInfo::Type type, Integer index, Integer servicedClients) {
  const char *strType = nullptr;
  switch (type) {
    case EmployeeInfo::Type::ClientManager:
      strType = "Client Manager";
      break;
    case EmployeeInfo::Type::CashDesk:
      strType = "Cash Desk";
      break;
    case EmployeeInfo::Type::CurrencyExchange:
      strType = "Currency Exchange";
      break;
    case EmployeeInfo::Type::VipClientManager:
      strType = "VIP Client Manager";
      break;
    default:
      strType = "Unknown";
      break;
  }
  std::fprintf(stdout, F_DATE " # " F_STR " # " F_UID " # " F_INT "\n", dateTime.date, strType, index, servicedClients);
}

void StdoutEventLog::errBankIsClosed() { std::fprintf(stdout, "Bank closed until 8:00\n"); }

void StdoutEventLog::errBankIsClosing(bool serviceInProgress) {
  if (serviceInProgress) {
    std::fprintf(stdout, "Bank is closed until tomorrow 8:00\n");
  } else {
    std::fprintf(stdout, "Bank is closing at 19:00\n");
  }
}

void StdoutEventLog::errWrongOperationNewClient() {
  std::fprintf(stdout, "Client error. Wrong operation for new client.\n");
}

void StdoutEventLog::errServiceNotAvailable() { std::fprintf(stdout, "Service not available.\n"); }

void StdoutEventLog::errAccountDoesNotExist() { std::fprintf(stdout, "Client error. Unknown account.\n"); }

void StdoutEventLog::errAccountIsClosed() { std::fprintf(stdout, "Account is closed.\n"); }

void StdoutEventLog::errAccessDenied() { std::fprintf(stdout, "Client error. Access denied.\n"); }

void StdoutEventLog::errOpenAccount(OpenResult result) {
  switch (result) {
    case OpenResult::TooManyAccounts:
      std::fprintf(stdout, "Client error. Active account limit reached.\n");
      break;
    case OpenResult::InvalidRequest:
      std::fprintf(stdout, "Invalid account request.\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errOpenLoan(OpenResult result) {
  switch (result) {
    case OpenResult::InvalidRequest:
      std::fprintf(stdout, "Invalid account request.\n");
      break;
    case OpenResult::AmountTooSmall:
      std::fprintf(stdout, "Loan too small.\n");
      break;
    case OpenResult::TooManyAccounts:
      std::fprintf(stdout, "Client error. Active account limit reached.\n");
      break;
    case OpenResult::BankInsufficientFunds:
      std::fprintf(stdout, "Can't process credit\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errOpenCreditCard(OpenResult result) {
  switch (result) {
    case OpenResult::InvalidRequest:
      std::fprintf(stdout, "Invalid account request.\n");
      break;
    case OpenResult::AmountTooSmall:
      std::fprintf(stdout, "Credit card limit too low.\n");
      break;
    case OpenResult::TooManyAccounts:
      std::fprintf(stdout, "Client error. Active account limit reached.\n");
      break;
    case OpenResult::BankInsufficientFunds:
      std::fprintf(stdout, "Can't process credit card\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errOpenDeposit(OpenResult result) {
  switch (result) {
    case OpenResult::InvalidRequest:
      std::fprintf(stdout, "Invalid account request.\n");
      break;
    case OpenResult::AmountTooSmall:
      std::fprintf(stdout, "Deposit too small.\n");
      break;
    case OpenResult::TooManyAccounts:
      std::fprintf(stdout, "Client error. Active account limit reached.\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errOpenDebitCard(OpenResult result) {
  switch (result) {
    case OpenResult::InvalidRequest:
      std::fprintf(stdout, "Invalid account request.\n");
      break;
    case OpenResult::TooManyAccounts:
      std::fprintf(stdout, "Client error. Active account limit reached.\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errClose(CloseResult result) {
  switch (result) {
    case CloseResult::InvalidAccount:
      std::fprintf(stdout, "Account closed.\n");
      break;
    case CloseResult::MustAutoClose:
      std::fprintf(stdout, "Account must be closed automatically\n");
      break;
    case CloseResult::CreditInAction:
      std::fprintf(stdout, "Credit in action\n");
      break;
    case CloseResult::NegativeBalance:
      std::fprintf(stdout, "Client error. Negative balance on closure.\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errCreditCardTooEarly() {
  std::fprintf(stdout, "Client error. Credit Card application not yet approved.\n");
}
void StdoutEventLog::errDebitCardTooEarly() {
  std::fprintf(stdout, "Client error. Debit Card application not yet approved.\n");
}
void StdoutEventLog::errCreditCardTooLate() {
  std::fprintf(stdout, "Client error. Credit Card application out of date.\n");
}
void StdoutEventLog::errDebitCardTooLate() {
  std::fprintf(stdout, "Client error. Debit Card application out of date.\n");
}

void StdoutEventLog::errWithdraw(WithdrawResult result) {
  switch (result) {
    case WithdrawResult::InvalidAccount:
      std::fprintf(stdout, "Account closed.\n");
      break;
    case WithdrawResult::InsufficientFunds:
    case WithdrawResult::CannotPayFee:
      std::fprintf(stdout, "Client error. Insufficient funds.\n");
      break;
    case WithdrawResult::InvalidOperation:
      std::fprintf(stdout, "Cannot withdraw yet.\n");
      break;
    case WithdrawResult::BankInsufficientFunds:
      std::fprintf(stdout, "Can't perform exchange\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errTopUp(TopUpResult result) {
  switch (result) {
    case TopUpResult::InvalidAccount:
      std::fprintf(stdout, "Account closed.\n");
      break;
    case TopUpResult::InvalidLoanAmount:
      std::fprintf(stdout, "Client error. Invalid loan payment amount.\n");
      break;
    case TopUpResult::InvalidOperation:
      std::fprintf(stdout, "Cannot top up this account.\n");
      break;
    case TopUpResult::CannotPayFee:
      std::fprintf(stdout, "Top up amount too small to pay fee.\n");
      break;
    case TopUpResult::BankInsufficientFunds:
      std::fprintf(stdout, "Can't perform exchange\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errExchange(ExchangeResult) { std::fprintf(stdout, "Can't perform exchange\n"); }

void StdoutEventLog::errTelephoneAccountDoesNotExist() {
  std::fprintf(stdout, "Incorrect telephone operation. Unknown account.\n");
}

void StdoutEventLog::errTelephoneAccessDenied() { std::fprintf(stdout, "Client Error. Access denied.\n"); }

void StdoutEventLog::errOnlineAccountDoesNotExist() {
  std::fprintf(stdout, "Incorrect online operation. Unknown account.\n");
}

void StdoutEventLog::errOnlineAccessDenied() { std::fprintf(stdout, "Incorrect online operation. Access denied.\n"); }

void StdoutEventLog::errOnlinePayment(WithdrawResult result) {
  switch (result) {
    case WithdrawResult::InvalidAccount:
      std::fprintf(stdout, "Account closed.\n");
      break;
    case WithdrawResult::InsufficientFunds:
    case WithdrawResult::CannotPayFee:
      std::fprintf(stdout, "Incorrect online operation. Insufficient funds\n");
      break;
    case WithdrawResult::InvalidOperation:
      std::fprintf(stdout, "Can't pay with this account yet.\n");
      break;
    case WithdrawResult::BankInsufficientFunds:
      std::fprintf(stdout, "Incorrect online operation. Can't perform exchange\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errOnlineTransfer(TransferResult result) {
  switch (result) {
    case TransferResult::InvalidAccount:
      std::fprintf(stdout, "Account closed.\n");
      break;
    case TransferResult::InvalidLoanAmount:
      std::fprintf(stdout, "Client error. Invalid loan payment amount.\n");
      break;
    case TransferResult::InsufficientFunds:
      std::fprintf(stdout, "Incorrect online operation. Insufficient funds\n");
      break;
    case TransferResult::CannotPayFee:
      std::fprintf(stdout, "Incorrect online operation. Can't withdraw tariff.\n");
      break;
    case TransferResult::InvalidOperation:
      std::fprintf(stdout, "Invalid transfer.\n");
      break;
    case TransferResult::BankInsufficientFunds:
      std::fprintf(stdout, "Incorrect online operation. Can't perform exchange\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::errOnlineInbound(TopUpResult result) {
  switch (result) {
    case TopUpResult::InvalidAccount:
      std::fprintf(stdout, "Account closed.\n");
      break;
    case TopUpResult::InvalidLoanAmount:
      std::fprintf(stdout, "Client error. Invalid loan payment amount.\n");
      break;
    case TopUpResult::CannotPayFee:
      std::fprintf(stdout, "Incorrect online operation. Can't withdraw tariff.\n");
      break;
    case TopUpResult::InvalidOperation:
      std::fprintf(stdout, "Invalid transfer.\n");
      break;
    case TopUpResult::BankInsufficientFunds:
      std::fprintf(stdout, "Incorrect online operation. Can't perform exchange\n");
      break;
    default:
      break;
  }
}

void StdoutEventLog::clientDefaulted() { std::fprintf(stdout, "Client defaulted\n"); }

void StdoutEventLog::bankDefaulted() { std::fprintf(stdout, "Bank defaulted\n"); }

void StdoutEventLog::analyticsClientActivity(Date date, const analytics::ClientActivity &clientActivity) {
  std::fprintf(stdout, F_DATE " [ ", date);
  bool first = true;
  for (auto it = clientActivity.operations.begin(); it != clientActivity.operations.end(); it++) {
    if (!first) {
      std::fprintf(stdout, ", ");
    }
    first = false;

    const analytics::ClientOperation &operation = *it;

    const char *strOp = nullptr;
    switch (operation.operation) {
      case analytics::OperationType::CheckBalance:
        strOp = "CheckBalance";
        break;
      case analytics::OperationType::AccountRequest:
        strOp = "AccountRequest";
        break;
      case analytics::OperationType::CloseAccount:
        strOp = "CloseAccount";
        break;
      case analytics::OperationType::WithdrawFunds:
        strOp = "WithdrawFunds";
        break;
      case analytics::OperationType::TopUpFunds:
        strOp = "TopUpFunds";
        break;
      case analytics::OperationType::LoanRequest:
        strOp = "LoanRequest";
        break;
      case analytics::OperationType::CreditCardRequest:
        strOp = "CreditCardRequest";
        break;
      case analytics::OperationType::CreditCardReceive:
        strOp = "CreditCardReceive";
        break;
      case analytics::OperationType::DepositRequest:
        strOp = "DepositRequest";
        break;
      case analytics::OperationType::DebitCardRequest:
        strOp = "DebitCardRequest";
        break;
      case analytics::OperationType::DebitCardReceive:
        strOp = "DebitCardReceive";
        break;
      case analytics::OperationType::CurrencyExchange:
        strOp = "CurrencyExchange";
        break;
      default:
        strOp = "Unknown";
        break;
    }
    std::fprintf(stdout, "{" F_TIMEONLY ", " F_STR "}", timeOnlyFormat(operation.time), strOp);
  }
  std::fprintf(stdout, " ]\n");
}

void StdoutEventLog::analyticsTransaction(const analytics::Transaction &transaction) {
  std::fprintf(stdout, F_TIME " # " F_UID "\n", timeFormat(transaction.dateTime), transaction.uid);
}

void StdoutEventLog::analyticsTransactionAmount(const analytics::Transaction &transaction) {
  std::fprintf(stdout, F_TIME " # " F_UID " # " F_MONEY "\n", timeFormat(transaction.dateTime), transaction.uid,
               moneyFormat(transaction.amount));
}

void StdoutEventLog::analyticsregularClient(const FixedString &name, Integer visitCount) {
  std::fprintf(stdout, F_STR " # " F_INT "\n", name.chars, visitCount);
}

void StdoutEventLog::analyticsrepeatedClient(const FixedString &name) { std::fprintf(stdout, F_STR "\n", name.chars); }
