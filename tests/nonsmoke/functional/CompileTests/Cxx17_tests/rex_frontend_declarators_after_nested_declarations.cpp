// A lambda or a statement expression in an initializer declares things of its
// own, which Clang lists between the declarators of the declaration around it.
int a = [] { return 1; }(), b = 2, c = [] { int q = 3; return q; }(), d;

struct S {
  int a = [] { return 1; }(), b = 2, c = [] { int q = 3; return q; }(), d = 0;
};

template <class T> T dependent(T t) {
  T first = [&] { T q = t; return q; }(), second = 2, *p = &second;
  return first + second + *p;
}

int statement_expression() {
  int first = ({ struct L { int v; } l{1}; l.v; }),
      second = ({ int q = 1, r = 2; q + r; }), third = second;
  return first + second + third;
}

int nested() {
  auto f = [](int x) {
    int p = [x] { int q = x; return q; }(), r = 1;
    return p + r;
  }, *g = &f;
  return f(1) + (*g)(2);
}

int for_initializer() {
  int sum = 0;
  for (int i = [] { return 0; }(), n = ({ int z = 3; z; }); i < n; ++i)
    sum += i;
  return sum;
}

// The block of a statement expression has no parent while it is translated.
int lambda_in_statement_expression() {
  return ({
    int s = 1;
    auto f = [&s] { int k = s; return k; };
    auto g = [f] { return ({ auto h = [f] { return f(); }; h(); }) + 1; };
    f() + g();
  });
}

// The declarators of one declaration in the initializer of an if or a switch.
int selection() {
  if (int x = 1, y = 2; x)
    switch (int z = [] { return 3; }(), w = 4; z) {
    case 3:
      return x + y + z + w;
    }
  return 0;
}

// The names come from the macro's arguments, not from its text.
#define TWO(x, y) int x = [] { int w = 1; return w; }(), y = 2
#define DECLARE(type, x, y) type x, y

struct M {
  DECLARE(int, m, n);
};
DECLARE(int, unary(int), binary(int, int));

int macro() {
  TWO(x, y);
  TWO(z, w);
  DECLARE(int *, p, q) = 3;
  return x + y + z + w + q;
}

int main() {
  S s;
  return a + b + c + d != 6 || s.a + s.b + s.c + s.d != 6 ||
         dependent(1) != 5 || statement_expression() != 7 || nested() != 5 ||
         for_initializer() != 3 || lambda_in_statement_expression() != 3 ||
         selection() != 10 || macro() != 9;
}
