#ifndef __LIBBANKSIM_PRINTER_HPP__
#define __LIBBANKSIM_PRINTER_HPP__

#include "LibBankSim/Data.hpp"

namespace bank {

struct TransactionLog {
  static void printTransfer(DateTime dateTime, Integer from, Integer to, Money amount);
  static void printWithdraw(DateTime dateTime, Integer from, Money amount);
  static void printDeposit(DateTime dateTime, Integer to, Money amount);
};

}  // namespace bank

#endif  // __LIBBANKSIM_PRINTER_HPP__
