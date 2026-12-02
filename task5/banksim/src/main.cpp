#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Analytics.hpp"
#include "LibBankSim/AnalyticsTransactionLog.hpp"
#include "LibBankSim/Bank.hpp"
#include "LibBankSim/Printer.hpp"
#include "LibBankSim/Reader.hpp"

using namespace bank;

int main() {
  static analytics::TransactionSet transactionSet;
  static analytics::ClientActivitySet clientActivitySet;

  static StdoutEventLog eventLog;
  static StderrTransactionLog baseTransactionLog;
  static analytics::AnalyticsTransactionLog transactionLog(transactionSet, baseTransactionLog);

  static AccountDatabase database(transactionLog);
  static Bank bank(clientActivitySet, transactionSet, database, eventLog);
  static StdinReader reader(database, bank);

  reader.readInit();
  reader.readEvents();

  return 0;
}
