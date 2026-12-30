// Constexpr variables of array types and as template arguments.

template <int N, typename T> constexpr T numbers[N] = {T(1), T(2)};
template <int N, typename T> constexpr T numbers<N, T *>[N] = {T(3), T(4)};
template <> constexpr int numbers<2, long>[2] = {5, 6};
template <> constexpr const int numbers<2, char>[2] = {7, 8};
template <typename T> constexpr int table[2][2] = {{1, 2}, {3, 4}};
template <typename T> constexpr int table<T *>[2][2] = {{5, 6}, {7, 8}};
template <typename T> constexpr int single = 1;
template <typename T> constexpr int single<T *> = 2;
template <> constexpr const int single<long> = 3;
template <typename T> struct holder {
  static constexpr T values[2] = {T(9), T(10)};
  template <typename U> static constexpr int nested[2] = {11, 12};
  template <typename U> static constexpr int nested<U *>[2] = {13, 14};
};

constexpr int first = 1, second = 2;
constexpr int const third = 3, fourth = 4;
constexpr auto fifth = 5, sixth = 6;
constexpr const int *pointer = nullptr, *next = nullptr, value = 7;
typedef const short fixed;
constexpr fixed redundant = 15;
constexpr struct tagged {
  int member;
} tag{16}, *no_tag = nullptr, tags[] = {{17}, {18}};
constexpr int twice(int argument) { return 2 * argument; }
constexpr int (*function)(int argument) = twice, (*functions[])(int) = {twice};
constexpr int tagged::*field = &tagged::member;
constexpr auto placed = &twice, again = &twice;
#if __cplusplus >= 201703L
template <typename T> constexpr auto closure = [](T t) { return t + 1; };
#else
template <typename T> constexpr T closure(T t) { return t + 1; }
#endif
template <typename T> constexpr T *null = nullptr;
struct groups {
  static constexpr long num = 8, den = 9;
};
template <typename T> struct dependent_groups {
  static constexpr T num = 10, den = 11, list[2] = {12, 13};
};

constexpr int implied = 5;
constexpr const int written = 6;
const int constant = 7;
constexpr const int *address = nullptr;
struct owner {
  static constexpr int member = 8;
};

template <int B, typename T> constexpr T add(T t) { return t + B; }
template <int B, typename T, typename U> constexpr T add(T t, U) { return t; }
template <int B> constexpr int get() { return B; }
template <const int &R, typename T> constexpr T refer(T t) { return t + R; }
template <const int &R> struct reference {
  static constexpr int get() { return R; }
};
template <const int *P> constexpr bool is_null() { return P == nullptr; }

template <typename T> struct user {
  static constexpr int bits = 4;
  static constexpr T sum(T t) {
    return add<bits>(t) + add<implied>(t) + add<written>(t) + add<constant>(t) +
           add<owner::member>(t);
  }
};
template <typename T> constexpr T from_template(T t) {
  constexpr int local = 1;
  return add<local>(t) + get<implied>() + refer<implied>(t) +
         refer<written>(t) + reference<owner::member>::get();
}

int main() {
  constexpr int local = 2;
  const int specializations = numbers<2, int>[0] + numbers<2, int *>[0] +
                              numbers<2, long>[0] + numbers<2, char>[0] +
                              table<int>[1][1] + table<int *>[1][1] +
                              single<int> + single<int *> + single<long>;
  if (specializations != 34)
    return 1;
  constexpr int members = holder<int>::values[1] + holder<int>::nested<int>[0] +
                          holder<int>::nested<int *>[0];
  if (members != 34)
    return 2;
  if (user<int>::sum(1) != 35 || from_template(1) != 28)
    return 3;
  if (add<local>(1) != 3 || get<local>() != 2 || refer<written>(1) != 7 ||
      reference<implied>::get() != 5 || !is_null<address>())
    return 4;
  constexpr long local_num = 14, local_den = 15;
  if (first + second + third + fourth + fifth + sixth + value != 28 ||
      pointer != next || groups::num + groups::den != 17 ||
      dependent_groups<int>::num + dependent_groups<int>::den != 21 ||
      local_num + local_den != 29)
    return 5;
  if (redundant + tag.*field + tags[1].member != 49 || no_tag != nullptr ||
      function(1) + functions[0](2) + placed(3) + again(4) != 20 ||
      closure<int>(5) != 6 || null<int> != nullptr)
    return 6;
  return 0;
}
