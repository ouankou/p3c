// A class that moves out of its function takes its constructors, its members
// and the qualified names that mention it along.
#include <cstdio>

namespace n {
int members() {
  class counter {
    int value;

  public:
    explicit counter(int v) : value(v) {}
    counter(const counter &o) : counter(o.value) {}
    ~counter() { value = -1; }
    int get() const { return value; }
    void add(int x) { value += x; }
    enum mode { off, on };
    struct part {
      int z;
    };
  };
  enum class color { red = 1, green };
  counter c(1);
  color k = color::red;
  counter::part p = {4};
#pragma omp parallel shared(c, k, p) num_threads(2)
#pragma omp single
  {
    c.add(2);
    k = color::green;
    int counter::part::*z = &counter::part::z;
    p.*z += counter::on;
    counter local(c);
    c.add(local.get());
  }
  return c.get() * 100 + (int)k * 10 + p.z;
}
} // namespace n

struct host {
  int x;
  int method();
  int in_region();
};

int host::method() {
  struct S {
    int a;
    host *h;
  } s = {x, this};
#pragma omp parallel shared(s) num_threads(2)
#pragma omp single
  s.a += s.h->x;
  return s.a;
}

// `this` in a method of a class that the region defines is not the host.
int host::in_region() {
  int r = 0;
#pragma omp parallel shared(r) num_threads(2)
#pragma omp single
  {
    struct local {
      int more;
      int two = this->more + 1;
      local(int v) : more(v) {}
      int get() { return more + this->two; }
    } l(3);
    r += l.get() * 10 + this->x + x;
  }
  return r;
}

static int derived() {
  struct base {
    int a;
    base(int v) : a(v) {}
    virtual int f() { return a; }
    virtual ~base() {}
  };
  struct child : base {
    child(int v) : base(v) {}
    int f() override { return a * 2 + base::f(); }
  };
  child c(3);
  base *b = &c;
  int r = 0;
#pragma omp parallel shared(b, r) num_threads(2)
#pragma omp single
  r = b->f();
  return r;
}

class shape {
  int id = 6;

protected:
  struct size {
    int w;
  };
  size s = {4};
  shape() = default;

public:
  using area = size;
  int number() const { return id; }
  int measure();
};

// The type uses only what it can use outside of the method, too.
int shape::measure() {
  struct square : shape {
    size other = {3};
    area result() { return {s.w * other.w + number()}; }
  } q;
  int r = 0;
#pragma omp parallel shared(q, r) num_threads(2)
#pragma omp single
  r = q.result().w;
  return r;
}

struct cube : shape {};

static int nested() {
  struct S {
    struct T {
      int a;
    } t;
    enum E { one = 1, two } e;
    struct {
      int z;
    } w;
  } s = {{1}, S::two, {4}};
  S::T other = {5};
#pragma omp parallel shared(s, other) num_threads(2)
#pragma omp single
  {
    S::T copy = s.t;
    s.t.a = copy.a + other.a;
    s.e = S::one;
    s.w.z += S::two;
  }
  return s.t.a * 100 + s.e * 10 + s.w.z;
}

static int declared_ahead() {
  struct S;
  struct T {
    S *next;
    int k;
  };
  struct S {
    T t;
    int x;
  };
  enum E : int;
  enum E : int { one = 1, two };
  S s = {{nullptr, 2}, 3};
  E e = two;
  s.t.next = &s;
#pragma omp parallel shared(s, e) num_threads(2)
#pragma omp single
  {
    S copy = s;
    e = one;
    s.x += copy.t.next->x + s.t.k + e;
  }
  return s.x;
}

namespace shapes {
struct point {
  int x, y;
};
enum color { red = 1, green };
template <class T> struct box {
  T value;
};
int area(const point &p) { return p.x * p.y; }
int origin = 7;
} // namespace shapes

// Outside of the function, the names that it introduces need qualifiers.
static int introduced_names() {
  using shapes::area;
  using shapes::origin;
  using shapes::point;
  namespace s = shapes;
  using namespace shapes;
  struct L : point {
    box<point> inner;
    s::color c = green;
    int run() const { return area(*this) + area(inner.value) + origin + c; }
  };
  typedef box<point> alias;
  L l;
  l.x = 2;
  l.y = 3;
  l.inner = alias{{1, 2}};
  alias a = l.inner;
  int r = 0;
#pragma omp parallel shared(l, a, r) num_threads(2)
#pragma omp single
  {
    L copy = l;
    r = copy.run() + a.value.y;
  }
  return r;
}

// The type can use the function since it is also declared ahead.
int twice(int x) { return 2 * x; }
static int prototype() {
  int twice(int);
  struct L {
    int run() { return twice(4); }
  } l;
  int r = 0;
#pragma omp parallel shared(l, r) num_threads(2)
#pragma omp single
  r = l.run();
  return r;
}

int main() {
  host h = {5};
  std::printf("%d %d %d\n", n::members(), h.method(), h.in_region());
  std::printf("%d %d %d\n", derived(), cube().measure(), nested());
  std::printf("%d %d %d\n", declared_ahead(), introduced_names(), prototype());
  return 0;
}
