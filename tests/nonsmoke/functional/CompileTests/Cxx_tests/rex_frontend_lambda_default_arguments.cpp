// Lambda expressions in default arguments, in default member initializers, and
// in the initializers of variable templates

inline int plain(int n = [] { return 1; }()) { return n; }
inline int call(int n = [](int a) { return a; }(1)) { return n; }
inline int pointer(int (*p)(int) = [](int a) { return a; }) { return p(1); }

// The first declaration has the default argument
int redeclared(int n = [](int a) { return a; }(5));
inline int redeclared(int n) { return n; }

namespace library {
int in_namespace(int n = [] { return 2; }()) { return n; }
} // namespace library

struct members {
  int n;
  int initialized = [] { return 4; }();
  members(int n = [] { return 3; }()) : n(n) {}
  int get(int k = [](auto x) { return x; }(2)) const {
    return n + k + initialized;
  }
};

template <class T> int fixed(T t, int n = [](int a) { return plain(a); }(4)) {
  return int(t) + n;
}
template <class T> int dependent(T t, int n = [](T a) { return int(a); }(4)) {
  return int(t) + n;
}
template <class T> int declared(T t, int n = [](T a) { return int(a); }(9));
template <class T> int declared(T t, int n) { return int(t) + n; }
template <class T, int N>
int generic(
    T t, int n = [](T a, auto b) {
      T values[N] = {a};
      return int(values[0]) + int(b) + N;
    }(4, 'a' - 'a')) {
  return int(t) + n;
}
template <class T> struct holder {
  template <class U>
  int get(U u, int n = [](T a, U b) { return int(a + b); }(1, 2)) {
    return int(u) + n;
  }
  template <class U> static int outside(U u, T t = [](U b) { return T(b); }(2));

  template <class U>
  static constexpr auto variable = [](U u) { return u + int(sizeof(T)); };
  template <class U>
  static constexpr auto variable<U *> = [](U *u) { return *u; };
};
template <class T> template <class U> int holder<T>::outside(U u, T t) {
  return int(u) + int(t);
}

// All kinds of statements and local declarations in the body
inline int statements(int n = [](int limit) {
  struct local {
    int first;
    int second = 1;
  };
  enum kind { none, some };
  using number = int;
  number sum = none;
  for (int i = 0; i < limit; ++i) {
    local object{i};
    sum += object.first + object.second;
  }
  switch (sum) {
  case 6:
    sum = some;
    break;
  default:
    goto end;
  }
  try {
    if (int copy = sum)
      throw copy;
  } catch (int e) {
    sum += e;
  } catch (...) {
    sum = none;
  }
  while (sum > 2)
    --sum;
end:
  return sum;
}(3)) {
  return n;
}
struct aggregates {
  int n;
  int initialized = [] {
    struct local {
      int value;
    } object{4};
    return object.value;
  }();
  aggregates();
};
inline aggregates::aggregates()
    : n([] {
        struct local {
          int value;
        };
        local object{3};
        return object.value;
      }()) {}

namespace library {
template <class T> auto variable = [](T t) { return t; };
template <class T> auto variable<T *> = [](T *t) { return *t; };
template <> auto variable<char> = [](char c) { return c + 1; };
} // namespace library

int main() {
  // The default arguments are evaluated for each call
  auto other = [] { return 1; };
  int result = plain() - other() + call() - 1 + pointer() - 1;
  result += redeclared() - 5 + library::in_namespace() - 2;
  result += members().get() - 9;
  result += fixed(1L) - 5 + dependent(1L) - 5 + declared(1L) - 10;
  result += generic<int, 2>(1) - 7;
  holder<int> object;
  result += object.get(1L) - 4 + holder<int>::outside(1L) - 3;
  static int i = 3;
  result += holder<char>::variable<int>(1) - 2;
  result += holder<char>::variable<int *>(&i) - 3;
  result += library::variable<int>(0) + library::variable<int *>(&i) - 3;
  result +=
      statements() - 2 + aggregates().n - 3 + aggregates().initialized - 4;
  return result + library::variable<char>(1) - 2;
}
