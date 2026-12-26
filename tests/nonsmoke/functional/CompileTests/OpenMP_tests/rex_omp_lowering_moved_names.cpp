// The body of an outlined region names everything from the global scope, which
// can need other qualifiers than the source has.
#include <cstdio>
#include <string>
#include <typeinfo>
#include <vector>

namespace {
enum class hidden { a, b = 2 };
struct plain {
  int v;
  static int twice(int x) { return 2 * x; }
  static int count;
};
int plain::count = 3;
} // namespace

namespace n {
namespace inner {
struct in {
  int v;
};
struct base {
  int a;
  virtual int f() { return 1; }
  virtual ~base() {}
};
struct child : base {
  enum class mode { x = 3 };
  enum { y = 4 };
  int f() override { return 10; }
  int run();
};
typedef child alias;
template <class T> struct holder {
  T value;
  typedef T type;
  static T zero() { return T(); }
};
int global = 5;

int child::run() {
  int r = 0;
#pragma omp parallel shared(r) num_threads(2)
#pragma omp single
  {
    r += base::f() + f(); // 11
    mode m = mode::x;
    r += (int)m + y; // 18
    alias other;
    base &b = other;
    r += b.base::f() + b.f(); // 29
    holder<int> h = {global};
    holder<child::mode>::type t = child::mode::x;
    r += h.value + holder<int>::zero() + (int)t; // 37
    base *p = new child;
    r += p->f() + (dynamic_cast<child *>(p) != nullptr); // 48
    delete p;
    r += int(sizeof(base) == sizeof(child)); // 49
  }
  return r;
}

int types() {
  int r = 0;
#pragma omp parallel shared(r) num_threads(2)
#pragma omp single
  {
    holder<in> i = {{2}};
    holder<holder<in>> k = {{{3}}};
    typedef holder<in> inner_alias;
    inner_alias *p = new holder<in>(i);
    const holder<in> &ref = static_cast<const holder<in> &>(*p);
    r += ref.value.v + ((holder<in> *)p)->value.v + k.value.value.v; // 7
    int in::*member = &in::v;
    int (*fp)(in) = nullptr;
    r += p->value.*member + (fp == nullptr) +
         (holder<in *>::zero() == nullptr); // 11
    delete p;
  }
  return r;
}

int declarations() {
  int r = 0;
#pragma omp parallel shared(r) num_threads(2)
#pragma omp single
  {
    struct local : holder<in> {
      in more;
      enum { size = sizeof(in) } e;
      local(int x) : holder<in>(), more() { value.v = more.v = x; }
      in f(const in &x) { return x; }
    } l(3);
    enum { a = sizeof(holder<in>), b } w = b;
    int bounds[sizeof(holder<in>)] = {1};
    in list[2] = {{4}, {5}};
    r += l.value.v + l.f(l.more).v + local::size; // 10
    r += w + bounds[0] + list[1].v;               // 21
    r += typeid(in) == typeid(holder<in>);
  }
  return r;
}
} // namespace inner
} // namespace n

class Box {
public:
  int put() {
    int r = 0;
#pragma omp parallel shared(r) num_threads(2)
#pragma omp single
    {
      Guard g = {4};
      Guard::bump();
      r = Guard::count + g.v + limit + total + (int)kind::k2 + twice(1);
    }
    return r;
  }
  struct Guard {
    int v;
    static int count;
    static void bump() { count++; }
  };
  enum { limit = 10 };
  enum class kind { k1, k2 = 100 };
  static const int total = 1000;
  static int twice(int x) { return 2 * x; }
};
int Box::Guard::count = 0;

static int directives() {
  using namespace std;
  using n::inner::holder;
  vector<int> numbers(3, 1);
  int r = 0;
#pragma omp parallel shared(numbers, r) num_threads(2)
#pragma omp single
  {
    vector<int> copy(numbers);
    string text = "abc";
    for (vector<int>::iterator i = copy.begin(); i != copy.end(); ++i)
      r += *i;
    for (auto v : copy)
      r += v;
    r += static_cast<int>(text.size()); // 9
    hidden h = hidden::b;
    plain q = {plain::twice(3)};
    r += static_cast<int>(h) + q.v + plain::count; // 20
    holder<string> named = {string("xy")};
    r += int(named.value.size()); // 22
  }
  return r;
}

int main() {
  n::inner::child c;
  std::printf("%d %d %d\n", c.run(), n::inner::types(),
              n::inner::declarations());
  std::printf("%d %d\n", Box().put(), directives());
  return 0;
}
