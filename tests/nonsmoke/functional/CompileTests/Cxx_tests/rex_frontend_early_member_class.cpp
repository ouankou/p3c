// A constructor template and a deduction guide need a private member class
// before the class template is complete.
template <typename T, T V> struct constant {
  static constexpr T value = V;
};
template <bool V> using flag = constant<bool, V>;
template <bool, typename T = void> struct enable {};
template <typename T> struct enable<true, T> {
  typedef T type;
};
template <bool B, typename T = void>
using enable_t = typename enable<B, T>::type;
template <typename... Ts> struct all : flag<(Ts::value && ...)> {};
template <typename... Ts> auto both(int) -> flag<(Ts::value && ...)>;
template <typename... Ts> struct every : decltype(both<Ts...>(0)) {};
template <typename T> struct negate : flag<!bool(T::value)> {};
template <typename T> struct is_small : flag<sizeof(T) < 3> {};
template <typename From, typename To>
struct converts : flag<__is_convertible(From, To)> {};

template <typename A, typename B> struct duo;
template <typename A, typename B> class duo_base {};
template <typename A, typename B> struct duo : public duo_base<A, B> {
  A first;
  B second;

private:
  struct zero {
    zero(int zero::*) {}
  };

public:
  template <typename U, enable_t<every<is_small<A>, negate<is_small<B>>,
                                       negate<converts<U, B>>>::value,
                                 bool> = false>
  duo(zero, U &&u) : first(), second(u) {}
  duo(A a, B b) : first(a), second(b) {}
};
template <typename A, typename B> duo(A, B) -> duo<A, B>;

int main() {
  duo<short, long> pair(short(1), 2L);
  duo deduced(short(3), 4L);
  return pair.first + pair.second + deduced.first + deduced.second - 10 +
         !all<is_small<short>, is_small<char>>::value;
}
