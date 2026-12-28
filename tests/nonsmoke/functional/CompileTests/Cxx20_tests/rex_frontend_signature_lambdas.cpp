// Lambdas and compound literals in the signatures of functions and in types.
// Every declaration of a function has its constraints, but each lambda has only
// one closure class.

// In constraints
template <class T>
int trailing(T)
  requires([] { return true; }())
{
  return 1;
}
template <class T>
  requires([] { return true; }())
int leading(T) {
  return 2;
}
template <class T>
int in_type(T)
  requires(sizeof(decltype([] {})) >= 1)
{
  return 3;
}
template <class T>
concept complete = [] { return sizeof(T) >= 1; }();
template <complete T> int by_concept(T) { return 4; }
template <class T>
  requires([](auto x) {
    auto positive = [&] { return x > 0; };
    return positive();
  }(sizeof(T)))
int nested(T t) {
  return [](T a) { return a; }(t);
}
template <class T>
  requires([] { return true; }())
struct constrained_class {
  int value = 5;
};
template <class T>
  requires([] { return true; }())
int constrained_variable = 6;

// In members, whose instances share the constraint of the template
template <class T> struct members {
  static constexpr bool ok = true;
  members()
    requires([] { return sizeof(T) >= 1; }())
  {}
  explicit members(int) noexcept(noexcept([] { return T(); }())) {}
  int method(T)
    requires(sizeof([] { return T(); }) >= 1)
  {
    return 7;
  }
  template <class U>
  auto generic(U u)
    requires([](U) { return ok; }(U()))
  {
    return u;
  }
  template <class U>
    requires([] { return sizeof(U) > 0; }())
  int only_declared(U);
  operator int() const
    requires([] { return true; }())
  {
    return 8;
  }
  friend int befriended(members)
    requires([] { return true; }())
  {
    return 9;
  }
};

// In types
decltype([] { return 10; }) object;
using function = decltype([](int a) {
  int b = a;
  return b + 1;
});
template <class T> int parameter(T, decltype([] {}) * = nullptr) { return 11; }
int size(int n = sizeof(decltype([] { return 'c'; }))) { return n; }
int noexcept_operand(int a) noexcept(noexcept([] { return 1; }())) { return a; }
template <class T>
auto trailing_return(T t) -> decltype([](T u) { return u; }(t)) {
  return t;
}

// Compound literals
namespace names {
typedef int pair[2];
struct point {
  int x;
};
} // namespace names
template <class T>
int literal(T)
  requires(sizeof((names::pair){1, 2}) == 2 * sizeof(int));
template <class T>
int literal(T)
  requires(sizeof((names::pair){1, 2}) == 2 * sizeof(int))
{
  return 12;
}
template <class T> struct literal_member {
  int get()
    requires(sizeof((int[]){1, 2, 3}) == 3 * sizeof(int))
  {
    return 13;
  }
};
int literal_operand(int a) noexcept(sizeof((int[]){1, 2}) == 8) { return a; }

int main() {
  int block_scope(int) noexcept(noexcept([] { return 1; }()));
  decltype([] { return 14; }) local;
  members<int> m;
  bool ok = trailing(0) == 1 && leading(0) == 2 && in_type(0) == 3 &&
            by_concept(0) == 4 && nested(20) == 20 &&
            constrained_class<int>().value == 5 &&
            constrained_variable<int> == 6 && m.method(0) == 7 &&
            m.generic('a') == 'a' && int(m) == 8 && befriended(m) == 9 &&
            int(members<char>(1)) == 8;
  ok = ok && object() == 10 && function{}(1) == 2 && parameter(0) == 11 &&
       size() == 1 && noexcept_operand(3) == 3 && trailing_return(4) == 4 &&
       literal(0) == 12 && literal_member<int>().get() == 13 &&
       literal_operand(5) == 5 && local() == 14;
  return ok ? 0 : 1;
}
