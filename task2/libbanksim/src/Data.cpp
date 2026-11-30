#include <LibBankSim/Data.hpp>
#include <cmath>

using namespace bank;

Money bank::bankRound(Money money) {
  if (std::isinf(money) || std::isnan(money)) {
    return money;
  }
  if (moneyEquals(money, 0)) {
    return 0;
  }

  int sign = 1;
  if (money < 0) {
    sign = -1;
    money = -money;
  }
  money = money * 1000.0;

  Integer intPart = static_cast<Integer>(std::floor(money));
  Money fracPart = money - intPart;

  Money result = money;
  if (moneyEquals(fracPart, 0.5)) {
    if (intPart % 2) {
      result = intPart + 1;
    } else {
      result = intPart;
    }
  } else if (fracPart < 0.5) {
    result = intPart;
  } else if (fracPart > 0.5) {
    result = intPart + 1;
  }

  return sign * result / 1000.0;
}

signed long long bank::moneyInt(Money money) { return static_cast<signed long long>(std::trunc(money)); }

unsigned int bank::moneyFrac(Money money) {
  if (money < 0) {
    money = -money;
  }
  long long intPart = moneyInt(money);
  Money fracPart = money - intPart;
  return static_cast<unsigned int>(std::floor(fracPart * 1000));
}
