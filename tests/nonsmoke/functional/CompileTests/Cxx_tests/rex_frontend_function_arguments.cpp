// Functions and variables as arguments of function templates.  Clang only keeps
// the name that is written for such an argument, without its conversion to the
// type of the parameter.

template <int (*F)()> int call() { return F(); }
template <int (&F)()> int call_reference() { return F(); }
template <int (*F)(int)> int call_with_one() { return F(1); }
template <int (*...F)()> int call_all() { return (F() + ...); }
template <auto F> int call_any() { return F(); }
template <typename T, int (*F)()> T call_and_add(T t) { return F() + t; }
template <typename T, T F> int call_type() { return F(); }
template <int (*F)()> int twice() { return 2 * F(); }
template <int (*F)()> int value = F();
template <int (*F)()> struct Call {
  static int run() { return F(); }
};
template <int (&F)()> struct CallReference {
  int run() const { return F(); }
};

// Instances of function templates
template <typename T> int size() { return sizeof(T); }
template <int N> int number() { return N; }
template <typename T> int size_of(T) { return sizeof(T); }
template <typename T> int quiet_size() noexcept { return sizeof(T); }
int quiet() noexcept { return 3; }

namespace sizes {
template <typename T> int size() { return sizeof(T) + 100; }
} // namespace sizes

// Overloaded functions
int overloaded(int) { return 1; }
int overloaded(long) { return 2; }

struct Plain {
  static int seven() { return 7; }
  static int quiet() noexcept { return 8; }
  template <typename T> static int size() { return sizeof(T) + 200; }
  template <typename T> static int quiet_size() noexcept { return sizeof(T); }
  template <typename T> int member() { return sizeof(T) + 300; }
  int quiet_member() noexcept { return 9; }
  template <typename T> static int variable;
  template <int (*F)()> int call() { return F(); }
};
template <typename T> int Plain::variable = sizeof(T) + 400;

template <typename T> struct Box {
  static int size() { return sizeof(T) + 500; }
  template <typename U> static int sizes() { return sizeof(T) + sizeof(U); }
};

template <int (Plain::*F)()> int call_member() { return (Plain().*F)(); }

// Instances of variable templates
template <typename T> T variable = T(3);
template <typename T> T array[3] = {1, 2, 3};
template <typename T> constexpr T constant = T(4);
template <int *P> int read() { return *P; }
template <int &R> int read_reference() { return R; }
template <const int &R> int read_constant() { return R; }
template <int (&A)[3]> int last() { return A[2]; }
template <int N> int literal() { return N; }
template <int &R> struct Read {
  int value = R;
};
template <typename T, T &R> T read_type() { return R; }

// Arguments that depend on a parameter of their own
template <typename T> int dependent() {
  return call<size<T>>() + call<size<char>>() + call<&sizes::size<T>>() +
         read_type<T, variable<T>>();
}

#define SIZE size<int>
#define VARIABLE variable<int>
#define CALL(name) call<name<char>>()

static int failures = 0;

static void check(int result, int expected) {
  if (result != expected)
    ++failures;
}

int main() {
  const int int_size = sizeof(int);
  struct Local {
    char bytes[11];
  };

  check(call<size<int>>(), int_size);
  check(call<&size<char>>(), 1);
  check(call<(size<char>)>(), 1);
  check(call<&(size<char>)>(), 1);
  check(call<size<Local>>(), 11);
  check(call<number<5>>(), 5);
  check(call<number<sizeof(char)>>(), 1);
  check(call<sizes::size<char>>(), 101);
  check(call<&sizes::size<char>>(), 101);
  check(call_reference<size<char>>(), 1);
  check(call_with_one<size_of<int>>(), int_size);
  check(call_with_one<size_of>(), int_size);
  check(call_all<size<char>, number<3>, &number<4>>(), 8);
  check(call_any<size<char>>(), 1);
  check(call_any<&number<6>>(), 6);
  check(call_and_add<int, number<6>>(2), 8);
  check(call_type<int (*)(), number<6>>(), 6);
  check(call<twice<number<6>>>(), 12);
  check(call<twice<twice<number<6>>>>(), 24);
  check(value<number<6>>, 6);
  check(Call<number<6>>::run(), 6);
  check(CallReference<number<6>>().run(), 6);

  // Overloaded functions
  check(call_with_one<overloaded>(), 1);
  check(call_with_one<&overloaded>(), 1);

  // Functions that throw nothing
  check(call<quiet>(), 3);
  check(call<&quiet>(), 3);
  check(call<quiet_size<char>>(), 1);
  check(call<Plain::quiet>(), 8);
  check(call<Plain::quiet_size<char>>(), 1);
  check(call_reference<quiet>(), 3);
  check(call_reference<Plain::quiet_size<char>>(), 1);
  check(call_member<&Plain::quiet_member>(), 9);

  // Members
  check(call<Plain::seven>(), 7);
  check(call<&Plain::seven>(), 7);
  check(call<Plain::size<char>>(), 201);
  check(call<&Plain::size<char>>(), 201);
  check(call_reference<Plain::size<char>>(), 201);
  check(call_member<&Plain::member<char>>(), 301);
  check(call<Box<char>::size>(), 501);
  check(call<Box<char>::sizes<char>>(), 2);
  check(call<&Box<char>::sizes<Local>>(), 12);
  check(Plain().call<number<6>>(), 6);
  check(Plain().Plain::call<Plain::size<char>>(), 201);

  // Variables
  check(read<&variable<int>>(), 3);
  check(read<array<int>>(), 1);
  check(read_reference<variable<int>>(), 3);
  check(read_reference<(variable<int>)>(), 3);
  check(read_reference<Plain::variable<char>>(), 401);
  check(read_constant<variable<int>>(), 3);
  check(last<array<int>>(), 3);
  check(literal<constant<int>>(), 4);
  check(literal<(constant<char>)>(), 4);
  Read<variable<int>> read_variable;
  check(read_variable.value, 3);

  check(dependent<char>(), 1 + 1 + 101 + 3);
  check(dependent<int>(), int_size + 1 + int_size + 100 + 3);

  // Names behind macros
  check(call<SIZE>(), int_size);
  check(call<&SIZE>(), int_size);
  check(call_reference<SIZE>(), int_size);
  check(read_reference<VARIABLE>(), 3);
  check(read<&VARIABLE>(), 3);
  check(CALL(size), 1);

  return failures;
}
