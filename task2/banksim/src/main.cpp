#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Bank.hpp"
#include "LibBankSim/Printer.hpp"
#include "LibBankSim/Reader.hpp"

using namespace bank;

int main() {
  static StdoutEventLog eventLog;
  static StderrTransactionLog transactionLog;
  static AccountDatabase database(transactionLog);
  static Bank bank(database, eventLog);
  static StdinReader reader(database, bank);

  reader.readInit();
  reader.readEvents();

  return 0;
}
