#ifndef __LIBWARESIM_WARES_HPP__
#define __LIBWARESIM_WARES_HPP__

#include <cstddef>

namespace ware {

enum class WareKind : int {
  Light = 0,
  Medium = 1,
  Heavy = 2,
};

constexpr std::size_t NumWareKinds = 3;
constexpr WareKind WareKinds[NumWareKinds] = {
    WareKind::Light,
    WareKind::Medium,
    WareKind::Heavy,
};

template <typename T>
class ByWareKind {
 public:
  using iterator = T *;
  using const_iterator = const T *;

  T &operator[](WareKind kind) { return items[static_cast<std::size_t>(kind)]; }
  const T &operator[](WareKind kind) const { return items[static_cast<std::size_t>(kind)]; }
  T &operator[](std::size_t index) { return items[index]; }
  const T &operator[](std::size_t index) const { return items[index]; }
  std::size_t size() const { return NumWareKinds; }

  constexpr iterator begin() noexcept { return items; }
  constexpr iterator end() noexcept { return items + NumWareKinds; }
  constexpr const_iterator begin() const noexcept { return items; }
  constexpr const_iterator end() const noexcept { return items + NumWareKinds; }
  constexpr const_iterator cbegin() const noexcept { return items; }
  constexpr const_iterator cend() const noexcept { return items + NumWareKinds; }

 private:
  T items[NumWareKinds]{};
};

typedef long long WareCount;

struct Pallet {
  WareKind kind = WareKind::Light;
  WareCount amount = 0;

  WareCount capacity() { return capacity(kind); }

  static WareCount capacity(WareKind kind) {
    WareCount cap[] = {100, 30, 4};
    return cap[static_cast<std::size_t>(kind)];
  }
};

}  // namespace ware

#endif  // __LIBWARESIM_WARES_HPP__
