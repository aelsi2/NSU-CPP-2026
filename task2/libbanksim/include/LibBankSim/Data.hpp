#ifndef __LIBBANKSIM_DATA_HPP__
#define __LIBBANKSIM_DATA_HPP__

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
  std::uint8_t hour;
  std::uint8_t minute;

  bool valid() const { return hour < 24 && minute < 60; }

  Time operator+(Time other) {
    return {
        .hour = static_cast<uint8_t>((hour + other.hour + (minute + other.minute) / 60)),
        .minute = static_cast<std::uint8_t>((minute + other.minute) % 60),
    };
  }

  int operator<=>(Time other) {
    if (hour < other.hour) {
      return -1;
    } else if (hour > other.hour) {
      return 1;
    }
    if (minute < other.minute) {
      return -1;
    } else if (minute > other.minute) {
      return 1;
    }
    return 0;
  }
};

struct DateTime {
  Date date;
  Time time;
};

struct FixedString {
  char chars[100];

  bool valid() const {
    for (std::size_t i = 0; i < sizeof(chars); i++) {
      if (chars[i] == '\0') {
        return true;
      }
    }
    return false;
  }

  bool operator==(const FixedString &other) { return valid() && other.valid() && std::strcmp(chars, other.chars) == 0; }
};

template <typename T>
concept HasUid = requires(T entry) {
  { entry.uid } -> std::convertible_to<const Integer>;
};

template <typename T, std::size_t Capacity = 100000>
  requires std::is_trivially_copy_assignable_v<T> && HasUid<T>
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
  requires std::is_trivially_copy_assignable_v<T>
class FixedVector {
 public:
  std::size_t size() { return count; }
  T &operator[](std::size_t index) { return entries[index]; }

  void add(T value) { entries[count++] = value; }
  void insert(std::size_t index, T value) {
    std::memmove(&entries[index + 1], &entries[index], sizeof(T) * (count - index));
    entries[index] = value;
    count++;
  }
  void remove(std::size_t index) {
    std::memmove(&entries[index], &entries[index + 1], sizeof(T) * (count - index - 1));
    count--;
  }
  void clear() { count = 0; }

 private:
  T entries[Capacity];
  std::size_t count = 0;
};

inline constexpr bool moneyEquals(Money left, Money right) {
  bank::Money epsilon = 0.001;
  return std::abs(left - right) < epsilon;
}

Money bankRound(Money money);
Integer moneyInt(Money money);
Integer moneyFrac(Money money);

}  // namespace bank

#endif  // __LIBBANKSIM_DATA_HPP__
