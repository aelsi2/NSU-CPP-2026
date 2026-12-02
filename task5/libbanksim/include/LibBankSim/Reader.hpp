#ifndef __LIBBANKSIM_READER_HPP__
#define __LIBBANKSIM_READER_HPP__

#include "LibBankSim/AccountDatabase.hpp"
#include "LibBankSim/Bank.hpp"
#include "LibBankSim/Events.hpp"

namespace bank {

class StdinReader {
 public:
  StdinReader(AccountDatabase &database, Bank &bank) : database(database), bank(bank) {}

  void readInit();
  void readEvents();

 private:
  void readAccountsInit();
  void readDepositsInit();
  void readCreditsInit();
  void readClientsInit();
  void readClientDepositsInit();
  void readBankAccountsInit();
  void readClientCreditsInit();
  void readEmployeesInit();
  void readExchangeRatesInit();

  bool parseStartOfDay();
  bool parseEndOfDay();
  bool parseEndOfMonth();
  bool parseEndOfQuarter();
  bool parseEndOfHalfYear();
  bool parseEndOfYear();

  bool parseTelephoneCall();

  bool parseOnlineCreditPayment();
  bool parseOnlineDebitPayment();
  bool parseOnlineTransfer();
  bool parseOnlineSelfTransfer();
  bool parseOnlineInbound();

  bool parsePersonalAppeal();
  bool parseClientService(events::ClientAppointment &appeal);
  bool parseCheckBalance(events::ClientAppointment &appeal);
  bool parseOpenAccount(events::ClientAppointment &appeal);
  bool parseCloseAccount(events::ClientAppointment &appeal);
  bool parseWithdrawFunds(events::ClientAppointment &appeal);
  bool parseTopUpFunds(events::ClientAppointment &appeal);
  bool parseLoanRequest(events::ClientAppointment &appeal);
  bool parseCreditCardRequest(events::ClientAppointment &appeal);
  bool parseCreditCardReceive(events::ClientAppointment &appeal);
  bool parseDepositRequest(events::ClientAppointment &appeal);
  bool parseDebitCardRequest(events::ClientAppointment &appeal);
  bool parseDebitCardReceive(events::ClientAppointment &appeal);
  bool parseCurrencyExchange(events::ClientAppointment &appeal);

  bool parseClientActivityReport();
  bool parseFindTransaction();
  bool parseLastTransactions();
  bool parseFindRegulars();
  bool parseFindRepeatedVisits();

  bool readLine();

  AccountDatabase &database;
  Bank &bank;
  char lineBuffer[1024];
};

}  // namespace bank

#endif  // __LIBBANKSIM_READER_HPP__
