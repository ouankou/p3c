// `constexpr` makes a variable const without the source writing it.  The
// written type leaves that const out for every declarator, including pointers
// to functions and members and specializations of variable templates.
namespace N {
template <class T> struct B {
  int v;
};
struct S {
  int v;
  int m(int);
  int c(int) const;
};
struct rex_x {
  int v;
};
void rex_x(int);
} // namespace N

constexpr int (*fp)(int) = nullptr;
constexpr int (*const cfp)(int) = nullptr;
constexpr int (*afp[2])(int) = {nullptr, nullptr};
constexpr int N::S::*dm = &N::S::v, N::S::*dm2 = nullptr;
constexpr const int N::S::*cdm = nullptr;
constexpr int (N::S::*mf)(int) = &N::S::m;
constexpr int (N::S::*cmf)(int) const = &N::S::c;
constexpr N::B<int> id{};
constexpr N::B<struct N::rex_x *> key_id{};
constexpr struct N::rex_x key{1};
constexpr struct N::rex_x *key_p = nullptr;
constexpr struct N::rex_x N::S::*key_dm = nullptr;

struct Members {
  static constexpr int (*fp)(int) = nullptr;
  static constexpr struct N::rex_x *key_p = nullptr;
  static constexpr int N::S::*dm = &N::S::v;
};

template <class T> constexpr T value = T(1);
template <> constexpr int value<int> = 4;
template <> constexpr const long value<long> = 4;
template <> constexpr const char *value<const char *> = "a";
template <> constexpr auto value<short> = 4;
template <> constexpr const auto value<char> = 4;
template <> constexpr int (*value<int (*)(int)>)(int) = nullptr;
template <class T> constexpr T *value<T *> = nullptr;
template <class T, int N> constexpr int value<T[N]> = N;
template const unsigned value<unsigned>;

template <class T> constexpr int (*function)(T) = nullptr;
template <> constexpr int (*function<int>)(int) = nullptr;
template <class T> constexpr int (*function<T *>)(T *) = nullptr;

int bound[value<int> + value<int[3]>];

int use() {
  constexpr struct N::rex_x local{2}, *local_p = nullptr;
  static constexpr int (*local_fp)(int) = nullptr;
  static constexpr int N::S::*local_dm = &N::S::v;
  return local.v + (local_p == key_p) + (local_fp == fp) + (local_dm == dm) +
         (function<int> == fp);
}
