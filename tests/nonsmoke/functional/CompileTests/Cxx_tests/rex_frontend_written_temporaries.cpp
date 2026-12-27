// Initializers that write a temporary object, with and without parentheses

typedef int number;
enum enumeration { zero };

struct object {
  int a, b;
  object(int a = 1, int b = 2) : a(a), b(b) {}
  object(const object &) = delete;
};
struct copied {
  int a, b;
  copied(int a = 1, int b = 2) : a(a), b(b) {}
  copied(const copied &other) : a(other.a), b(other.b) {}
  ~copied() { a = 0; }
};
struct aggregate {
  int a, b;
};
struct taker {
  int sum;
  taker(copied);
  taker(copied, copied);
};
taker::taker(copied x) : sum(x.a) {}
taker::taker(copied x, copied y) : sum(x.a + y.a) {}

// Members and bases
struct scalars {
  number n;
  int *p;
  enumeration e;
  bool b;
  scalars()
      : n(((number()))), p((decltype(p)())), e(enumeration()), b(bool()) {}
};
struct members {
  object m, n, o, p, q;
  members()
      : m(object(3, 4)), n((object(3, 4))), o((object())), p(object{5, 6}),
        q((object{5, 6})) {}
};
struct aggregates {
  aggregate a, b, c, d;
  aggregates()
      : a(aggregate{1, 2}), b((aggregate{1, 2})), c(aggregate()),
        d((aggregate())) {}
};
struct derived : copied {
  derived() : copied(copied(3, 4)) {}
  derived(int) : copied((copied(3, 4))) {}
  derived(long) : copied(copied()) {}
  derived(char) : copied((copied{})) {}
  derived(short) : derived(derived(1)) {}
};
template <class T> struct dependent {
  T a, b, c;
  dependent() : a((T())), b(T()), c(T{}) {}
};

// A reference to a function
void callee() {}
struct function_reference {
  void (&function)();
  function_reference(void (&f)()) : function(f) {}
  function_reference() : function(callee) {}
};
int take(void (&function)()) {
  function();
  return 0;
}

// Variables: without the parentheses, some of these declare functions
int first((int()));
number second((number()));

int variables() {
  int i((int()));
  const int c((int())), d = int();
  static int s((int()));
  if (int condition = (int()))
    return condition;
  copied x((copied())), y((copied(3))), z((copied{})), v(copied{});
  object direct{object(3)}, braces{(object(3))};
  return i + c + d + s + x.a - 1 + y.a - 3 + z.a - 1 + v.a - 1 + direct.a - 3 +
         braces.a - 3;
}
int arguments() {
  taker a((copied())), b(copied(3)), c(copied(), copied(2)), d{copied(4)};
  taker e{copied()}, f = taker(copied(5)), g((copied()), copied());
  taker *h = new taker((copied(2)));
  function_reference r(callee), t{callee};
  auto closure = [n((int())), m(copied(4)), o{copied(6)}] {
    return n + m.a + o.a;
  };
  int result = a.sum - 1 + b.sum - 3 + c.sum - 3 + d.sum - 4 + e.sum - 1;
  result += f.sum - 5 + g.sum - 2 + h->sum - 2 + closure() - 10;
  delete h;
  return result + take(callee) + take(r.function) + take(t.function);
}

int main() {
  scalars s;
  members m;
  aggregates a;
  int result = s.n + (s.p != nullptr) + s.e + s.b;
  result += m.m.a - 3 + m.n.b - 4 + m.o.a - 1 + m.p.b - 6 + m.q.a - 5;
  result += a.a.a - 1 + a.b.b - 2 + a.c.a + a.d.b;
  result += derived().a - 3 + derived(1).b - 4 + derived(1L).a - 1;
  result += derived('a').b - 2 + derived(short(1)).a - 3;
  result += dependent<int>().a + dependent<object>().b.a - 1;
  return result + first + second + variables() + arguments();
}
