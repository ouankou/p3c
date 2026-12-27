// `decltype(auto)` keeps the references that `auto` drops, so the output must
// have the keyword of the source.

template <class T, class U> struct same {
  static constexpr bool value = false;
};
template <class T> struct same<T, T> {
  static constexpr bool value = true;
};

int number = 1;
const int constant = 2;

decltype(auto) reference() { return (number); }
decltype(auto) value() { return number; }
auto copy() { return (number); }
auto trailing() -> decltype(auto) { return (number); }
decltype(auto) declared(int &x);
decltype(auto) declared(int &x) { return (x); }

template <class T> decltype(auto) forward(T &&x) {
  return static_cast<T &&>(x);
}
template <class T> auto drop(T &&x) { return static_cast<T &&>(x); }

struct members {
  int first = 3;
  decltype(auto) get() { return (first); }
  decltype(auto) get() const { return (first); }
  auto read() { return (first); }
  static decltype(auto) shared() { return (number); }
};

template <class T> struct holder {
  T first;
  decltype(auto) get() { return (first); }
  template <class U> decltype(auto) other(U &u) { return (u); }
};

template <decltype(auto) N> struct parameter {
  static constexpr bool is_reference = false;
};
template <decltype(auto) N> int use() { return N; }

static_assert(same<decltype(reference()), int &>::value, "reference");
static_assert(same<decltype(value()), int>::value, "value");
static_assert(same<decltype(copy()), int>::value, "copy");
static_assert(same<decltype(trailing()), int &>::value, "trailing");
static_assert(same<decltype(declared(number)), int &>::value, "declared");
static_assert(same<decltype(forward(number)), int &>::value, "forward");
static_assert(same<decltype(drop(number)), int>::value, "drop");
static_assert(same<decltype(members().get()), int &>::value, "member");
static_assert(same<decltype(members().read()), int>::value, "auto member");
static_assert(same<decltype(members::shared()), int &>::value, "static");
static_assert(same<decltype(holder<int>().get()), int &>::value, "holder");
static_assert(same<decltype(holder<int>().other(constant)), const int &>::value,
              "member template");

int main() {
  decltype(auto) alias = (number);
  decltype(auto) plain = number;
  auto automatic = (number);
  decltype(auto) moved = static_cast<int &&>(number);
  static_assert(same<decltype(alias), int &>::value, "alias");
  static_assert(same<decltype(plain), int>::value, "plain");
  static_assert(same<decltype(automatic), int>::value, "automatic");
  static_assert(same<decltype(moved), int &&>::value, "moved");
  alias = 5;
  reference() += 1;
  trailing() += 1;
  declared(number) += 1;
  forward(number) += 1;

  auto lambda = [](int &x) -> decltype(auto) { return (x); };
  auto generic = [](auto &x) -> decltype(auto) { return (x); };
  auto without = [](auto &x) -> auto { return (x); };
  lambda(number) += 1;
  generic(number) += 1;
  static_assert(same<decltype(without(number)), int>::value, "lambda");

  members object;
  object.get() += 1;
  holder<int> other{1};
  other.get() += 1;
  other.other(number) += 1;
  if (decltype(auto) condition = (number))
    condition += 1;
  for (decltype(auto) i = (number); i < 14; ++i)
    ;
  auto *pointer = new auto(1);
  int result = number + plain + automatic + object.first + other.first +
               use<4>() + *pointer - 27;
  delete pointer;
  return result;
}
