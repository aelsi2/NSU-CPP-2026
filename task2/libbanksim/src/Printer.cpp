#include <LibBankSim/Printer.hpp>
#include <cstdio>

using namespace bank;

#define F_TIME "%u # %u:%u"
#define F_UID "%llu"
#define F_MONEY "%llu.%03llu"

#define moneyFormat(money) moneyInt(money), moneyFrac(money)

void TransactionLog::printWithdraw(DateTime dateTime, Integer from, Money amount) {
  std::fprintf(stderr, F_TIME " # " F_UID " -> # " F_MONEY "\n", dateTime.date, dateTime.time.hour,
               dateTime.time.minute, from, moneyFormat(amount));
}

void TransactionLog::printDeposit(DateTime dateTime, Integer to, Money amount) {
  std::fprintf(stderr, F_TIME " # -> " F_UID " # " F_MONEY "\n", dateTime.date, dateTime.time.hour,
               dateTime.time.minute, to, moneyFormat(amount));
}

void TransactionLog::printTransfer(DateTime dateTime, Integer from, Integer to, Money amount) {
  std::fprintf(stderr, F_TIME " # " F_UID " -> " F_UID " # " F_MONEY "\n", dateTime.date, dateTime.time.hour,
               dateTime.time.minute, from, to, moneyFormat(amount));
}
