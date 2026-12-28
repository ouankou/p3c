// Using-declarations with several names

namespace names {
int first() { return 1; }
int second() { return 2; }
struct third {
  int value = 3;
};
} // namespace names

using names::first, names::second, names::third;

struct base {
  int a, b;
  typedef int number;
  explicit base(int value) : a(value), b(value + 1) {}
  int sum() const { return a + b; }
  int sum(int more) const { return sum() + more; }
};

struct members : private base {
  using base::a, base::b, base::sum;
  using base::number, base::base;
  number c = 5;
};

struct one_line : private base {
  using base::base, base::a, base::number, base::sum;
  int d = 6;
};

template <class T> struct dependent : private T {
  using T::a, T::b, T::sum;
  using typename T::number;
  using T::T;
  number e = 7;
};

template <class... Ts> struct all : Ts... {
  using Ts::operator()...;
};

struct call_int {
  int operator()(int) const { return 10; }
};
struct call_pointer {
  int operator()(int *) const { return 20; }
};

int main() {
  using names::first, names::second, names::third;
  int errors = 0;
  errors += first() + second() + third().value != 6;
  members m(1);
  errors += m.a + m.b + m.sum() + m.sum(1) + m.c != 15;
  one_line o(2);
  errors += o.a + o.sum() + o.sum(1) + o.d != 19;
  dependent<base> d(3);
  errors += d.a + d.b + d.sum() + d.sum(1) + d.e != 29;
  all<call_int, call_pointer> calls;
  errors += calls(1) + calls(&errors) != 30;
  return errors;
}
