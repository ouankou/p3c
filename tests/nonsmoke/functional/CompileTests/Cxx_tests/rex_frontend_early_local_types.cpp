// Types that a function's body declares and something needs before the body.
template <typename T> constexpr bool is_small = sizeof(T) <= 64;
template <typename F> int call(F f) { return is_small<F> ? f(1) : f(2); }

// In a deduced return type.
auto member() {
  {
    struct local {
      int value;
      int get() const { return value; }
    };
    { return local{7}; }
  }
}
template <typename T> auto dependent(T t) {
  {
    struct local {
      T value;
    };
    return local{t};
  }
}
auto enumeration() {
  for (;;) {
    enum class local : char { value = 3 };
    return local::value;
  }
}
auto in_do() {
  do {
    union local {
      int number;
      char letter;
    };
    local result;
    result.number = 5;
    return result;
  } while (true);
}
auto unnamed() {
  enum { value = 2 };
  return value;
}
template <typename F> auto closure(F f) {
  return [f](auto x) { return f + x; };
}
template <typename F> auto local_class(F f) {
  struct local {
    F value;
    int operator()(int x) { return value + x; }
  };
  return local{f};
}
auto stored = closure(3);
template <typename T> int uses(T t) {
  auto first = closure(1);
  auto second = local_class(2);
  return first(t) + second(t) + stored(t);
}

// A member of a local class that an earlier member calls.
inline int later_member() {
  struct local {
    int value;
    int twice() const { return 2 * get(); }
    int get() const { return value; }
  } l{3};
  return l.twice();
}

// In the arguments of an instantiated variable.
int in_block() {
  int n = 1;
  { return call([&](int i) { return n + i; }); }
}
int in_if(int n) {
  if (n > 0) {
    return call([&](int i) { return n + i; });
  }
  return 0;
}
int in_for() {
  int sum = 0;
  for (int k = 0; k < 2; ++k) {
    sum += call([&](int i) { return k + i; });
  }
  return sum;
}
int in_try() {
  try {
    return call([](int i) { return i; });
  } catch (int e) {
    return call([&](int i) { return e + i; });
  }
}
int in_catch() {
  try {
    throw 3;
  } catch (int e) {
    return call([&](int i) { return e + i; });
  }
}
int in_lambda() {
  auto outer = [](int n) {
    { return call([&](int i) { return n + i; }); }
  };
  return outer(4);
}
int in_switch(int n) {
  switch (n) {
  case 1: {
    return call([&](int i) { return n + i; });
  }
  }
  return 0;
}
int in_nested_blocks() {
  int n = 1;
  {
    while (n < 3) {
      n = call([&](int i) { return n + i; });
    }
  }
  return n;
}
int in_statement_expression() {
  return ({
    int n = 5;
    call([&](int i) { return n + i; });
  });
}
template <typename T> T in_template(T n) {
  if (n) {
    return call([&](int i) { return n + i; });
  }
  return n;
}

int main() {
  int types = member().get() + dependent(2L).value +
              static_cast<int>(enumeration()) + in_do().number + unnamed() +
              uses(1) + later_member();
  int closures = in_block() + in_if(1) + in_for() + in_try() + in_catch() +
                 in_lambda() + in_switch(1) + in_nested_blocks() +
                 in_statement_expression() + in_template(1);
  return types - 34 + closures - 30;
}
