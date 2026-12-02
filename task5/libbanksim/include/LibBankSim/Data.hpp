#ifndef __LIBBANKSIM_DATA_HPP__
#define __LIBBANKSIM_DATA_HPP__

#include <algorithm>
#include <cassert>
#include <cctype>
#include <concepts>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace bank {

enum class TransactionResult {
  OK,
  FromBalanceTooLow,
  ToBalanceTooHigh,
};

typedef unsigned long long Integer;
typedef double Real;
typedef double Money;
typedef unsigned int Date;

struct Time {
  int hour;
  int minute;

  Time normalize() const {
    return {
        .hour = hour + minute / 60,
        .minute = minute % 60,
    };
  }

  Time operator+(const Time &other) { return Time{hour + other.hour, minute + other.minute}.normalize(); }
  auto operator<=>(const Time &other) const = default;

  constexpr static Time minutes(std::uint8_t num) {
    return {
        .hour = static_cast<std::uint8_t>(num / 60),
        .minute = static_cast<std::uint8_t>(num % 60),
    };
  }
  constexpr static Time zero() { return {0, 0}; }
};

struct DateTime {
  Date date;
  Time time;

  DateTime normalize() const {
    return {
        .date = date + time.normalize().hour / 24,
        .time = {time.normalize().hour % 24, time.normalize().minute},
    };
  }

  DateTime operator+(Time other) { return DateTime{date, time + other}.normalize(); }
  auto operator<=>(const DateTime &other) const = default;

  constexpr static DateTime zero() { return {0, Time::minutes(0)}; }
  constexpr static DateTime at(Date date, int hour = 0, int minute = 0) { return {date, Time{hour, minute}}; }
};

struct FixedString {
  char chars[100];

  FixedString() { chars[0] = '\0'; }

  FixedString(const char *chars) { std::strcpy(this->chars, chars); }

  bool valid() const {
    for (std::size_t i = 0; i < sizeof(chars); i++) {
      if (chars[i] == '\0') {
        return true;
      }
    }
    return false;
  }

  void trimTrailingWhitespace() {
    if (!valid()) {
      return;
    }
    std::size_t len = strlen(chars);
    while (len > 0 && std::isspace(static_cast<unsigned char>(chars[len - 1]))) {
      len--;
    }
    chars[len] = '\0';
  }

  bool operator==(const FixedString &other) const {
    return valid() && other.valid() && std::strcmp(chars, other.chars) == 0;
  }
};

template <typename T>
concept HasUid = requires(T entry) {
  { entry.uid } -> std::convertible_to<const Integer>;
};

template <typename T, std::size_t Capacity = 100000>
  requires std::is_trivially_copy_assignable_v<T> && std::is_trivially_copyable_v<T> && HasUid<T>
class Table {
 public:
  T *find(Integer uid) {
    sort();
    return static_cast<T *>(std::bsearch(&uid, &entries, count, sizeof(T), &Table::compare));
  }
  std::size_t size() const { return count; }
  T &operator[](std::size_t index) {
    sort();
    return entries[index];
  }

  void insert(T value) {
    assert(count < Capacity && "Table overflow");
    if (!sorted) {
      entries[count++] = value;
      return;
    }
    std::size_t bottom = 0;
    std::size_t top = count;
    while (top - bottom > 0) {
      std::size_t mid = (bottom + top) / 2;
      if (value.uid <= entries[mid].uid) {
        top = mid;
      } else {
        bottom = mid + 1;
      }
    }

    std::size_t index = bottom;
    std::memmove(&entries[index + 1], &entries[index], sizeof(T) * (count - index));
    entries[index] = value;
    count++;
  }
  void remove(Integer uid) {
    sort();
    T *entry = find(uid);
    if (entry) {
      std::size_t index = entry - &entries[0];
      std::memmove(&entries[index], &entries[index + 1], sizeof(T) * (count - index - 1));
      count--;
    }
  }
  void clear() {
    count = 0;
    sorted = false;
  }

  Integer lastId() {
    if (size() == 0) {
      return 0;
    }
    sort();
    return entries[size() - 1].uid;
  }

  void sort() {
    if (sorted) {
      return;
    }
    std::qsort(&entries, count, sizeof(T), &Table::compareEntries);
    sorted = true;
  }

 private:
  static int compare(const void *a, const void *b) {
    const auto &arg1 = *static_cast<const Integer *>(a);
    const auto &arg2 = *static_cast<const T *>(b);

    if (arg1 < arg2.uid) {
      return -1;
    } else if (arg1 > arg2.uid) {
      return 1;
    } else {
      return 0;
    }
  }
  static int compareEntries(const void *a, const void *b) {
    const auto &arg1 = *static_cast<const T *>(a);
    const auto &arg2 = *static_cast<const T *>(b);

    if (arg1.uid < arg2.uid) {
      return -1;
    } else if (arg1.uid > arg2.uid) {
      return 1;
    } else {
      return 0;
    }
  }

  T entries[Capacity];
  std::size_t count = 0;
  bool sorted = false;
};

template <typename T, std::size_t Capacity>
class FixedVector {
 public:
  FixedVector() : count(0) {}

  FixedVector(const FixedVector &vector) : count(vector.count) {
    for (std::size_t index = 0; index < vector.count; index++) {
      new (&entries[index].value) T(vector.entries[index].value);
    }
  }

  FixedVector(FixedVector &&vector) : count(vector.count) {
    for (std::size_t index = 0; index < vector.count; index++) {
      new (&entries[index].value) T(std::move(vector.entries[index].value));
    }
  }

  FixedVector &operator=(const FixedVector &vector) {
    if (this == &vector) {
      return *this;
    }
    clear();
    for (std::size_t index = 0; index < vector.count; index++) {
      new (&entries[index].value) T(vector.entries[index].value);
    }
    count = vector.count;
    return *this;
  }

  FixedVector &operator=(FixedVector &&vector) {
    if (this == &vector) {
      return *this;
    }
    clear();
    for (std::size_t index = 0; index < vector.count; index++) {
      new (&entries[index].value) T(std::move(vector.entries[index].value));
    }
    count = vector.count;
    return *this;
  }

  ~FixedVector() { clear(); }

  std::size_t size() const { return count; }

  T &operator[](std::size_t index) { return entries[index].value; }
  const T &operator[](std::size_t index) const { return entries[index].value; }

  T &front() { return entries[0].value; }
  const T &front() const { return entries[0].value; }

  void push_back(T &&value) { insert(count, std::move(value)); }
  void push_back(const T &value) { insert(count, value); }
  void pop_front() { remove(0); }

  void insert(std::size_t index, T &&value) {
    assert(index <= count && "Invalid insert position");
    assert(count < Capacity && "FixedVector overflow");
    for (std::size_t i = count; i > index; i--) {
      new (&entries[i].value) T(std::move(entries[i - 1].value));
      entries[i - 1].value.~T();
    }
    new (&entries[index].value) T(std::move(value));
    count++;
  }

  void insert(std::size_t index, const T &value) {
    assert(index <= count && "Invalid insert position");
    assert(count < Capacity && "FixedVector overflow");
    for (std::size_t i = count; i > index; i--) {
      new (&entries[i].value) T(std::move(entries[i - 1].value));
      entries[i - 1].value.~T();
    }
    new (&entries[index].value) T(value);
    count++;
  }

  void remove(std::size_t index) {
    assert(index < count && "Invalid remove position");
    entries[index].value.~T();
    for (std::size_t i = index + 1; i < count; i++) {
      new (&entries[i - 1].value) T(std::move(entries[i].value));
      entries[i].value.~T();
    }
    count--;
  }

  void clear() {
    for (std::size_t index = 0; index < count; index++) {
      entries[index].value.~T();
    }
    count = 0;
  }

 private:
  union Slot {
    T value;
    Slot() {}
    ~Slot() {}
  };

  Slot entries[Capacity];
  std::size_t count = 0;
};

inline constexpr bool moneyEquals(Money left, Money right) {
  bank::Money epsilon = 0.001;
  return std::abs(left - right) < epsilon;
}

Money bankRound(Money money);
signed long long moneyInt(Money money);
unsigned int moneyFrac(Money money);

}  // namespace bank

#endif  // __LIBBANKSIM_DATA_HPP__
