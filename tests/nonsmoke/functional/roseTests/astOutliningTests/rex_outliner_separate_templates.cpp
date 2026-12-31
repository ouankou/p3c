// Only one of these outlined functions can get a file of its own: a template
// stays with its instances.  The other ones use private names of classes, which
// their declarations ahead of the classes can't.
#include <vector>

static int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1

template <typename T> T sum(const std::vector<T> &values, T start) {
  T result = start;
#pragma rose_outline
  {
    for (unsigned i = 0; i < values.size(); i++)
      result += values[i];
  }
  return result;
}

class list {
  typedef int hidden;
  typedef hidden *place;
  using row = hidden[3];
  enum kind { small, large };
  struct cell {
    int a, b;
  };
  typedef cell *cells;
  int secret;

public:
  typedef long wide;
  list() : secret(5) {}
  int private_names(int n);
  int public_names(int n);
  int inside(int n) {
    hidden x = n;
    place p = &x;
#pragma rose_outline
    {
      *p += secret;
      x += 1;
    }
    return x;
  }
};

int list::private_names(int n) {
  hidden x = n;
  place p = &x;
  row r = {1, 2, 3};
  kind k = small;
  cell c = {4, 5};
  cells q = &c;
  wide w = 7;
#pragma rose_outline
  {
    *p += secret;
    r[1] += x;
    k = large;
    q->a += c.b;
    w += r[1];
  }
  return x + r[1] + k + c.a + w;
}

int list::public_names(int n) {
  wide w = n;
  std::vector<int>::size_type s = 4;
#pragma rose_outline
  {
    w += s;
  }
  return w;
}

// More classes with private members than four
class one {
  int n = 1;
  friend int all(int);
};
class two {
  int n = 2;
  friend int all(int);
};
class three {
  int n = 3;
  friend int all(int);
};
class four {
  int n = 4;
  friend int all(int);
};
class five {
  int n = 5;
  friend int all(int);
};
int all(int start) {
  one a;
  two b;
  three c;
  four d;
  five e;
#pragma rose_outline
  {
    start += a.n + b.n + c.n + d.n + e.n;
  }
  return start;
}

int main() {
  std::vector<int> values(3, 2);
  CHECK(sum(values, 1) == 7);
  CHECK(sum(std::vector<double>(2, 0.5), 1.5) == 2.5);
  list l;
  CHECK(l.private_names(1) == 6 + 8 + 1 + 9 + 15);
  CHECK(l.public_names(2) == 6);
  CHECK(l.inside(3) == 9);
  CHECK(all(10) == 25);
  return errors;
}
