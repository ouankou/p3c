// The parameters of a requires-expression belong to that expression, not to a
// function. A constraint may also name a type whose expression spells a
// function type.

struct Plain {};
struct Added {
  int value;
};
int operator+(Added left, Added right) { return left.value + right.value; }

template <class T, class U>
concept not_added = !requires(T &&t, U &&u) { operator+(static_cast<T &&>(t), static_cast<U &&>(u)); };

template <class T>
concept two_bytes = requires(T t) { requires sizeof(t) == 2; };

template <class T> T &&make() noexcept;

template <class T, class U>
using common = decltype(false ? make<T (&)()>()() : make<U (&)()>()());

template <class T, class U, int Step = 1> struct select : select<T, U, Step + 1> {};

template <class T, class U>
  requires requires { typename common<T, U>; }
struct select<T, U, 3> {
  using type = common<T, U>;
  static constexpr int step = 3;
};

template <class T, class U> struct select<T, U, 4> {
  using type = void;
  static constexpr int step = 4;
};

int main() {
  static_assert(not_added<Plain, Plain>);
  static_assert(!not_added<Added, Added>);
  static_assert(two_bytes<char16_t> && !two_bytes<char>);
  static_assert(sizeof(select<char, long long>::type) == sizeof(long long));
  if (select<char, long long>::step != 3)
    return 1;
  if (select<Plain, Added>::step != 4)
    return 2;
  return Added{2} + Added{3} == 5 ? 0 : 3;
}
