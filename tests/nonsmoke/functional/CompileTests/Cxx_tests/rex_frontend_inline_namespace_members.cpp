// Declarations of the members of an inline or nested namespace that are
// written in an enclosing one, with and without a qualifier.
namespace library {
inline namespace version {
template <typename T> struct hash {
  static constexpr int value = 0;
};
template <typename T> constexpr int size = 0;
template <typename T> int function(T) { return 0; }
template <typename T> struct holder {
  int get();
  struct nested;
  static int count;
  template <typename U> int convert(U);
};
struct plain {
  int get();
  struct nested;
  static int count;
  enum class kind : int;
};
} // namespace version
namespace detail {
template <typename T> struct hash {
  static constexpr int value = 0;
};
int function(int);
} // namespace detail
} // namespace library

template <int N> struct number {};

namespace library {
// Without a qualifier.
template <> struct hash<number<0>>;
template <> struct hash<number<0>> {
  static constexpr int value = 1;
};
template <typename T> struct hash<T *>;
template <typename T> struct hash<T *> {
  static constexpr int value = 2;
};
template <typename T> struct hash<T &> {
  static constexpr int value = 3;
};
template struct hash<char>;
template <> constexpr int size<number<0>> = 4;
template <typename T> constexpr int size<T *> = 5;
template const int size<char>;
template <> int function(number<0>);
template <> int function(number<0>) { return 6; }
template int function(char);
template <typename T> int holder<T>::get() { return 7; }
template <> int holder<number<0>>::get() { return 8; }
template <typename T> struct holder<T>::nested {
  int value = 9;
};
template <typename T> int holder<T>::count = 10;
template <typename T> template <typename U> int holder<T>::convert(U) {
  return 11;
}
int plain::get() { return 12; }
struct plain::nested {
  int value = 13;
};
int plain::count = 14;
enum class plain::kind : int { value = 15 };

// With one.
template <> struct version::hash<number<1>>;
template <> struct version::hash<number<1>> {
  static constexpr int value = 16;
};
template <typename T> struct version::hash<T[]> {
  static constexpr int value = 17;
};
template struct version::hash<long>;
template <> constexpr int version::size<number<1>> = 18;
template <typename T> constexpr int version::size<T &> = 19;
template const int version::size<long>;
template <> int version::function(number<1>);
template <> int version::function(number<1>) { return 20; }
template int version::function(long);
template <> int version::holder<number<1>>::get() { return 21; }
template <typename T> struct detail::hash<T *>;
template <typename T> struct detail::hash<T *> {
  static constexpr int value = 22;
};
template <> struct detail::hash<int> {
  static constexpr int value = 23;
};
int detail::function(int) { return 24; }
} // namespace library

int main() {
  using namespace library;
  const int classes = library::hash<number<0>>::value + hash<int *>::value +
                      hash<int &>::value + hash<char>::value;
  const int variables = size<number<0>> + size<int *> + size<char>;
  int functions = library::function(number<0>()) + library::function('a');
  int members = holder<int>().get() + holder<number<0>>().get() +
                holder<int>::nested().value + holder<int>::count +
                holder<int>().convert(1);
  int plains = plain().get() + plain::nested().value + plain::count +
               int(plain::kind::value);
  int qualified = hash<number<1>>::value + hash<int[]>::value +
                  size<number<1>> + size<int &> +
                  library::function(number<1>()) +
                  holder<number<1>>().get() + detail::hash<int *>::value +
                  detail::hash<int>::value + detail::function(1);
  return classes + variables + functions + members + plains + qualified - 300;
}
