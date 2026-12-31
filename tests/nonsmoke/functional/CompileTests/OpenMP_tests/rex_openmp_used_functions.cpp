// Using declarations bring functions of several scopes together. A class hides
// those of its base classes that have the same parameters.
int g(int);
long g(double);
namespace A {
int f(int);
}
namespace A2 {
long f(double);
}
namespace Api {
using A::f;
using A2::f;
} // namespace Api
namespace Outer {
using Api::f;
}
namespace Late {
using Outer::f;
int f(const char *);
} // namespace Late
namespace A {
int f(char *, int);
}
namespace Global {
using ::g;
int g(const char *);
} // namespace Global
namespace Alias = Outer;
struct One {
  int m(int);
  int own(int);
};
struct Two {
  long m(double);
  long own(double);
};
struct Facade : One, Two {
  using One::m;
  using Two::m;
};
struct Plain : Facade {};
struct User : Plain {
  using Plain::m;
  int m(const char *);
};
struct Typed : Facade {
  typedef Facade base;
  using base::m;
  int m(const char *);
};
template <typename T> struct Box {
  int b(T);
  long b(const char *);
};
struct FromBox : Box<double> {
  using Box<double>::b;
  int b(int, int);
};
struct Statics {
  static int s(int);
  static long s(double);
};
struct UsesStatics : Statics {
  using Statics::s;
  static int s(const char *);
};
namespace library {
inline namespace v1 {
int h(int);
long h(double);
} // namespace v1
int h(const char *);
} // namespace library
namespace N {
using library::h;
}
// A function and a template don't hide each other.
struct Numbers {
  int *one(int);
  int *two(int) const;
  static int *three(int);
  template <typename Number = int> long four(int);
};
struct Counts : Numbers {
  using Numbers::four;
  using Numbers::one;
  using Numbers::three;
  using Numbers::two;
  template <typename Number = int> long one(int);
  template <typename Number = int> long two(int) const;
  template <typename Number = int> static long three(int);
  int *four(int);
};
int run(int n, double x, User u, Typed t, FromBox b, UsesStatics s, Counts c,
        const char *cs) {
  (void)(Outer::f(n) > 0);
#pragma omp parallel if (Outer::f(n) > 0)
  ;
  (void)(Outer::f(n) > 0);
#pragma acc parallel if (Outer::f(n) > 0)
  ;
  (void)(Outer::f(x) > 0);
#pragma omp parallel if (Outer::f(x) > 0)
  ;
  (void)(Outer::f(x) > 0);
#pragma acc parallel if (Outer::f(x) > 0)
  ;
  (void)(Late::f(n) > 0);
#pragma omp parallel if (Late::f(n) > 0)
  ;
  (void)(Late::f(n) > 0);
#pragma acc parallel if (Late::f(n) > 0)
  ;
  (void)(Late::f(x) > 0);
#pragma omp parallel if (Late::f(x) > 0)
  ;
  (void)(Late::f(x) > 0);
#pragma acc parallel if (Late::f(x) > 0)
  ;
  (void)(Late::f(cs) > 0);
#pragma omp parallel if (Late::f(cs) > 0)
  ;
  (void)(Late::f(cs) > 0);
#pragma acc parallel if (Late::f(cs) > 0)
  ;
  (void)(Alias::f(x) > 0);
#pragma omp parallel if (Alias::f(x) > 0)
  ;
  (void)(Alias::f(x) > 0);
#pragma acc parallel if (Alias::f(x) > 0)
  ;
  (void)(Global::g(n) > 0);
#pragma omp parallel if (Global::g(n) > 0)
  ;
  (void)(Global::g(n) > 0);
#pragma acc parallel if (Global::g(n) > 0)
  ;
  (void)(Global::g(x) > 0);
#pragma omp parallel if (Global::g(x) > 0)
  ;
  (void)(Global::g(x) > 0);
#pragma acc parallel if (Global::g(x) > 0)
  ;
  (void)(Global::g(cs) > 0);
#pragma omp parallel if (Global::g(cs) > 0)
  ;
  (void)(Global::g(cs) > 0);
#pragma acc parallel if (Global::g(cs) > 0)
  ;
  (void)(u.m(n) > 0);
#pragma omp parallel if (u.m(n) > 0)
  ;
  (void)(u.m(n) > 0);
#pragma acc parallel if (u.m(n) > 0)
  ;
  (void)(u.m(x) > 0);
#pragma omp parallel if (u.m(x) > 0)
  ;
  (void)(u.m(x) > 0);
#pragma acc parallel if (u.m(x) > 0)
  ;
  (void)(u.m(cs) > 0);
#pragma omp parallel if (u.m(cs) > 0)
  ;
  (void)(u.m(cs) > 0);
#pragma acc parallel if (u.m(cs) > 0)
  ;
  (void)(t.m(n) > 0);
#pragma omp parallel if (t.m(n) > 0)
  ;
  (void)(t.m(n) > 0);
#pragma acc parallel if (t.m(n) > 0)
  ;
  (void)(t.m(x) > 0);
#pragma omp parallel if (t.m(x) > 0)
  ;
  (void)(t.m(x) > 0);
#pragma acc parallel if (t.m(x) > 0)
  ;
  (void)(t.m(cs) > 0);
#pragma omp parallel if (t.m(cs) > 0)
  ;
  (void)(t.m(cs) > 0);
#pragma acc parallel if (t.m(cs) > 0)
  ;
  (void)(b.b(x) > 0);
#pragma omp parallel if (b.b(x) > 0)
  ;
  (void)(b.b(x) > 0);
#pragma acc parallel if (b.b(x) > 0)
  ;
  (void)(b.b(cs) > 0);
#pragma omp parallel if (b.b(cs) > 0)
  ;
  (void)(b.b(cs) > 0);
#pragma acc parallel if (b.b(cs) > 0)
  ;
  (void)(b.b(n, n) > 0);
#pragma omp parallel if (b.b(n, n) > 0)
  ;
  (void)(b.b(n, n) > 0);
#pragma acc parallel if (b.b(n, n) > 0)
  ;
  (void)(s.s(n) > 0);
#pragma omp parallel if (s.s(n) > 0)
  ;
  (void)(s.s(n) > 0);
#pragma acc parallel if (s.s(n) > 0)
  ;
  (void)(s.s(x) > 0);
#pragma omp parallel if (s.s(x) > 0)
  ;
  (void)(s.s(x) > 0);
#pragma acc parallel if (s.s(x) > 0)
  ;
  (void)(UsesStatics::s(cs) > 0);
#pragma omp parallel if (UsesStatics::s(cs) > 0)
  ;
  (void)(UsesStatics::s(cs) > 0);
#pragma acc parallel if (UsesStatics::s(cs) > 0)
  ;
  (void)(N::h(n) > 0);
#pragma omp parallel if (N::h(n) > 0)
  ;
  (void)(N::h(n) > 0);
#pragma acc parallel if (N::h(n) > 0)
  ;
  (void)(N::h(x) > 0);
#pragma omp parallel if (N::h(x) > 0)
  ;
  (void)(N::h(x) > 0);
#pragma acc parallel if (N::h(x) > 0)
  ;
  (void)(N::h(cs) > 0);
#pragma omp parallel if (N::h(cs) > 0)
  ;
  (void)(N::h(cs) > 0);
#pragma acc parallel if (N::h(cs) > 0)
  ;
  {
    using Outer::f;
    (void)(f(n) > 0);
#pragma omp parallel if (f(n) > 0)
    ;
    (void)(f(n) > 0);
#pragma acc parallel if (f(n) > 0)
    ;
    (void)(f(x) > 0);
#pragma omp parallel if (f(x) > 0)
    ;
    (void)(f(x) > 0);
#pragma acc parallel if (f(x) > 0)
    ;
  }
  {
    using ::g;
    (void)(g(n) > 0);
#pragma omp parallel if (g(n) > 0)
    ;
    (void)(g(n) > 0);
#pragma acc parallel if (g(n) > 0)
    ;
    (void)(g(x) > 0);
#pragma omp parallel if (g(x) > 0)
    ;
    (void)(g(x) > 0);
#pragma acc parallel if (g(x) > 0)
    ;
  }
  (void)(*c.one(n) > 0);
#pragma omp parallel if (*c.one(n) > 0)
  ;
  (void)(*c.one(n) > 0);
#pragma acc parallel if (*c.one(n) > 0)
  ;
  (void)(*c.two(n) > 0);
#pragma omp parallel if (*c.two(n) > 0)
  ;
  (void)(*c.two(n) > 0);
#pragma acc parallel if (*c.two(n) > 0)
  ;
  (void)(*c.three(n) > 0);
#pragma omp parallel if (*c.three(n) > 0)
  ;
  (void)(*c.three(n) > 0);
#pragma acc parallel if (*c.three(n) > 0)
  ;
  (void)(*c.four(n) > 0);
#pragma omp parallel if (*c.four(n) > 0)
  ;
  (void)(*c.four(n) > 0);
#pragma acc parallel if (*c.four(n) > 0)
  ;
  return 0;
}

namespace hidden {
struct Base {
  int same(int);
  int same(double);
  int q(int) const;
  int q(int);
  int r(const int);
  int st(int);
  virtual int virt(int);
  int virt(double);
  int two(int, int);
  int ref(int) &;
  int pf(int(int));
  int ar(int *);
};
struct Middle : Base {
  using Base::same;
  long same(long);
};
struct Derived : Base {
  using Base::same;
  long same(int);
  using Base::q;
  long q(int) const;
  long r(int);
  using Base::r;
  static long st(int);
  using Base::st;
  int virt(int) override;
  using Base::two;
  using Base::virt;
  long two(int, int = 1);
  long two(int, long);
  long ref(int) &;
  using Base::pf;
  using Base::ref;
  long pf(int (*)(int));
  using Base::ar;
  long ar(int[3]);
};
struct Last : Middle {
  using Middle::same;
  long same(int);
};
struct Left {
  int f(int);
};
struct Right {
  int f(double);
  int g(int);
};
struct Both : Left, Right {
  using Left::f;
  using Right::f;
  long g(int);
};
int func(int);
int run(int n, double x, long l, Derived d, const Derived c, Last e, Both b,
        int *q) {
  (void)(d.same(n) > 0);
#pragma omp parallel if (d.same(n) > 0)
  ;
  (void)(d.same(n) > 0);
#pragma acc parallel if (d.same(n) > 0)
  ;
  (void)(d.same(x) > 0);
#pragma omp parallel if (d.same(x) > 0)
  ;
  (void)(d.same(x) > 0);
#pragma acc parallel if (d.same(x) > 0)
  ;
  (void)(d.q(n) > 0);
#pragma omp parallel if (d.q(n) > 0)
  ;
  (void)(d.q(n) > 0);
#pragma acc parallel if (d.q(n) > 0)
  ;
  (void)(c.q(n) > 0);
#pragma omp parallel if (c.q(n) > 0)
  ;
  (void)(c.q(n) > 0);
#pragma acc parallel if (c.q(n) > 0)
  ;
  (void)(d.r(n) > 0);
#pragma omp parallel if (d.r(n) > 0)
  ;
  (void)(d.r(n) > 0);
#pragma acc parallel if (d.r(n) > 0)
  ;
  (void)(d.st(n) > 0);
#pragma omp parallel if (d.st(n) > 0)
  ;
  (void)(d.st(n) > 0);
#pragma acc parallel if (d.st(n) > 0)
  ;
  (void)(Derived::st(n) > 0);
#pragma omp parallel if (Derived::st(n) > 0)
  ;
  (void)(Derived::st(n) > 0);
#pragma acc parallel if (Derived::st(n) > 0)
  ;
  (void)(d.virt(n) > 0);
#pragma omp parallel if (d.virt(n) > 0)
  ;
  (void)(d.virt(n) > 0);
#pragma acc parallel if (d.virt(n) > 0)
  ;
  (void)(d.virt(x) > 0);
#pragma omp parallel if (d.virt(x) > 0)
  ;
  (void)(d.virt(x) > 0);
#pragma acc parallel if (d.virt(x) > 0)
  ;
  (void)(d.two(n) > 0);
#pragma omp parallel if (d.two(n) > 0)
  ;
  (void)(d.two(n) > 0);
#pragma acc parallel if (d.two(n) > 0)
  ;
  (void)(d.two(n, n) > 0);
#pragma omp parallel if (d.two(n, n) > 0)
  ;
  (void)(d.two(n, n) > 0);
#pragma acc parallel if (d.two(n, n) > 0)
  ;
  (void)(d.two(n, l) > 0);
#pragma omp parallel if (d.two(n, l) > 0)
  ;
  (void)(d.two(n, l) > 0);
#pragma acc parallel if (d.two(n, l) > 0)
  ;
  (void)(d.ref(n) > 0);
#pragma omp parallel if (d.ref(n) > 0)
  ;
  (void)(d.ref(n) > 0);
#pragma acc parallel if (d.ref(n) > 0)
  ;
  (void)(d.pf(func) > 0);
#pragma omp parallel if (d.pf(func) > 0)
  ;
  (void)(d.pf(func) > 0);
#pragma acc parallel if (d.pf(func) > 0)
  ;
  (void)(d.ar(q) > 0);
#pragma omp parallel if (d.ar(q) > 0)
  ;
  (void)(d.ar(q) > 0);
#pragma acc parallel if (d.ar(q) > 0)
  ;
  (void)(e.same(n) > 0);
#pragma omp parallel if (e.same(n) > 0)
  ;
  (void)(e.same(n) > 0);
#pragma acc parallel if (e.same(n) > 0)
  ;
  (void)(e.same(l) > 0);
#pragma omp parallel if (e.same(l) > 0)
  ;
  (void)(e.same(l) > 0);
#pragma acc parallel if (e.same(l) > 0)
  ;
  (void)(e.same(x) > 0);
#pragma omp parallel if (e.same(x) > 0)
  ;
  (void)(e.same(x) > 0);
#pragma acc parallel if (e.same(x) > 0)
  ;
  (void)(b.f(n) > 0);
#pragma omp parallel if (b.f(n) > 0)
  ;
  (void)(b.f(n) > 0);
#pragma acc parallel if (b.f(n) > 0)
  ;
  (void)(b.f(x) > 0);
#pragma omp parallel if (b.f(x) > 0)
  ;
  (void)(b.f(x) > 0);
#pragma acc parallel if (b.f(x) > 0)
  ;
  (void)(b.g(n) > 0);
#pragma omp parallel if (b.g(n) > 0)
  ;
  (void)(b.g(n) > 0);
#pragma acc parallel if (b.g(n) > 0)
  ;
  return 0;
}
} // namespace hidden

namespace chains {
namespace A {
int f(int);
}
namespace B {
long f(double);
using A::f;
} // namespace B
namespace B2 {
using A::f;
long f(double);
} // namespace B2
namespace C {
using B::f;
}
namespace C2 {
using B2::f;
}
namespace D {
using C::f;
int f(const char *);
} // namespace D
struct Base {
  int m(int);
  int m(const char *);
};
struct Mid1 : Base {
  using Base::m;
  long m(double);
};
struct Mid2 : Base {
  long m(double);
  using Base::m;
};
struct Mid3 : Base {
  long m(double);
  using Base::m;
  long m(int);
};
struct L1 : Mid1 {
  using Mid1::m;
  int m(char *, int);
};
struct L2 : Mid2 {
  using Mid2::m;
  int m(char *, int);
};
struct L3 : Mid3 {
  int m(char *, int);
  using Mid3::m;
};
int run(int n, double x, L1 a, L2 b, L3 c, char *s) {
  (void)(C::f(n) > 0);
#pragma omp parallel if (C::f(n) > 0)
  ;
  (void)(C::f(n) > 0);
#pragma acc parallel if (C::f(n) > 0)
  ;
  (void)(C::f(x) > 0);
#pragma omp parallel if (C::f(x) > 0)
  ;
  (void)(C::f(x) > 0);
#pragma acc parallel if (C::f(x) > 0)
  ;
  (void)(C2::f(n) > 0);
#pragma omp parallel if (C2::f(n) > 0)
  ;
  (void)(C2::f(n) > 0);
#pragma acc parallel if (C2::f(n) > 0)
  ;
  (void)(C2::f(x) > 0);
#pragma omp parallel if (C2::f(x) > 0)
  ;
  (void)(C2::f(x) > 0);
#pragma acc parallel if (C2::f(x) > 0)
  ;
  (void)(D::f("x") > 0);
#pragma omp parallel if (D::f("x") > 0)
  ;
  (void)(D::f("x") > 0);
#pragma acc parallel if (D::f("x") > 0)
  ;
  (void)(D::f(n) > 0);
#pragma omp parallel if (D::f(n) > 0)
  ;
  (void)(D::f(n) > 0);
#pragma acc parallel if (D::f(n) > 0)
  ;
  (void)(D::f(x) > 0);
#pragma omp parallel if (D::f(x) > 0)
  ;
  (void)(D::f(x) > 0);
#pragma acc parallel if (D::f(x) > 0)
  ;
  (void)(a.m(n) > 0);
#pragma omp parallel if (a.m(n) > 0)
  ;
  (void)(a.m(n) > 0);
#pragma acc parallel if (a.m(n) > 0)
  ;
  (void)(a.m(x) > 0);
#pragma omp parallel if (a.m(x) > 0)
  ;
  (void)(a.m(x) > 0);
#pragma acc parallel if (a.m(x) > 0)
  ;
  (void)(a.m("x") > 0);
#pragma omp parallel if (a.m("x") > 0)
  ;
  (void)(a.m("x") > 0);
#pragma acc parallel if (a.m("x") > 0)
  ;
  (void)(a.m(s, n) > 0);
#pragma omp parallel if (a.m(s, n) > 0)
  ;
  (void)(a.m(s, n) > 0);
#pragma acc parallel if (a.m(s, n) > 0)
  ;
  (void)(b.m(n) > 0);
#pragma omp parallel if (b.m(n) > 0)
  ;
  (void)(b.m(n) > 0);
#pragma acc parallel if (b.m(n) > 0)
  ;
  (void)(b.m(x) > 0);
#pragma omp parallel if (b.m(x) > 0)
  ;
  (void)(b.m(x) > 0);
#pragma acc parallel if (b.m(x) > 0)
  ;
  (void)(b.m("x") > 0);
#pragma omp parallel if (b.m("x") > 0)
  ;
  (void)(b.m("x") > 0);
#pragma acc parallel if (b.m("x") > 0)
  ;
  (void)(c.m(n) > 0);
#pragma omp parallel if (c.m(n) > 0)
  ;
  (void)(c.m(n) > 0);
#pragma acc parallel if (c.m(n) > 0)
  ;
  (void)(c.m(x) > 0);
#pragma omp parallel if (c.m(x) > 0)
  ;
  (void)(c.m(x) > 0);
#pragma acc parallel if (c.m(x) > 0)
  ;
  (void)(c.m("x") > 0);
#pragma omp parallel if (c.m("x") > 0)
  ;
  (void)(c.m("x") > 0);
#pragma acc parallel if (c.m("x") > 0)
  ;
  {
    using C2::f;
    (void)(f(n) > 0);
#pragma omp parallel if (f(n) > 0)
    ;
    (void)(f(n) > 0);
#pragma acc parallel if (f(n) > 0)
    ;
    (void)(f(x) > 0);
#pragma omp parallel if (f(x) > 0)
    ;
    (void)(f(x) > 0);
#pragma acc parallel if (f(x) > 0)
    ;
  }
  return 0;
}
} // namespace chains

namespace inlined {
namespace A {
inline namespace v1 {
int h(int);
struct E {};
int e(E, int);
} // namespace v1
long h(double);
long e(E, double);
namespace Deep {
int q(int);
}
inline namespace v2 {
inline namespace v3 {
int h(const char *);
}
} // namespace v2
using namespace Deep;
} // namespace A
namespace B {
using A::h;
using A::q;
} // namespace B
namespace C {
inline namespace d {}
long w(double);
namespace d {
int w(int);
}
} // namespace C
int run(int n, double x, const char *s, A::E a) {
  (void)(A::h(n) > 0);
#pragma omp parallel if (A::h(n) > 0)
  ;
  (void)(A::h(n) > 0);
#pragma acc parallel if (A::h(n) > 0)
  ;
  (void)(A::h(x) > 0);
#pragma omp parallel if (A::h(x) > 0)
  ;
  (void)(A::h(x) > 0);
#pragma acc parallel if (A::h(x) > 0)
  ;
  (void)(A::h(s) > 0);
#pragma omp parallel if (A::h(s) > 0)
  ;
  (void)(A::h(s) > 0);
#pragma acc parallel if (A::h(s) > 0)
  ;
  (void)(A::q(n) > 0);
#pragma omp parallel if (A::q(n) > 0)
  ;
  (void)(A::q(n) > 0);
#pragma acc parallel if (A::q(n) > 0)
  ;
  (void)(B::h(n) > 0);
#pragma omp parallel if (B::h(n) > 0)
  ;
  (void)(B::h(n) > 0);
#pragma acc parallel if (B::h(n) > 0)
  ;
  (void)(B::h(x) > 0);
#pragma omp parallel if (B::h(x) > 0)
  ;
  (void)(B::h(x) > 0);
#pragma acc parallel if (B::h(x) > 0)
  ;
  (void)(B::h(s) > 0);
#pragma omp parallel if (B::h(s) > 0)
  ;
  (void)(B::h(s) > 0);
#pragma acc parallel if (B::h(s) > 0)
  ;
  (void)(B::q(n) > 0);
#pragma omp parallel if (B::q(n) > 0)
  ;
  (void)(B::q(n) > 0);
#pragma acc parallel if (B::q(n) > 0)
  ;
  (void)(C::w(n) > 0);
#pragma omp parallel if (C::w(n) > 0)
  ;
  (void)(C::w(n) > 0);
#pragma acc parallel if (C::w(n) > 0)
  ;
  (void)(C::w(x) > 0);
#pragma omp parallel if (C::w(x) > 0)
  ;
  (void)(C::w(x) > 0);
#pragma acc parallel if (C::w(x) > 0)
  ;
  (void)(e(a, n) > 0);
#pragma omp parallel if (e(a, n) > 0)
  ;
  (void)(e(a, n) > 0);
#pragma acc parallel if (e(a, n) > 0)
  ;
  (void)(e(a, x) > 0);
#pragma omp parallel if (e(a, x) > 0)
  ;
  (void)(e(a, x) > 0);
#pragma acc parallel if (e(a, x) > 0)
  ;
  (void)(A::v1::h(n) > 0);
#pragma omp parallel if (A::v1::h(n) > 0)
  ;
  (void)(A::v1::h(n) > 0);
#pragma acc parallel if (A::v1::h(n) > 0)
  ;
  return 0;
}
} // namespace inlined

// Functions that hide used ones, where one of the two is static
namespace hidden_statics {
struct B {
  static int *f(int);
  int g(int);
  static int h(int);
  static int r(int);
  int c(int) const;
  int *k(int) &;
  static int m(int, int = 2);
  int both(int);
  int *both(int) const;
  static double *d2(int);
  static int *t(const int);
  int vol(int) volatile;
};
struct D : B {
  using B::f;
  long f(int) const;
  using B::g;
  static long g(int);
  using B::h;
  long *h(int);
  static long r(int);
  using B::c;
  using B::r;
  static long c(int);
  using B::k;
  static long *k(int);
  using B::m;
  long m(int, int) const;
  static long both(int);
  using B::both;
  long d2(int) &;
  using B::d2;
  long t(int) volatile;
  using B::t;
  long vol(int) const;
  using B::vol;
};
struct M : B {
  using B::f;
  double *f(int) &;
};
struct L : M {
  using M::f;
  static char *f(int);
};
struct S1 {
  static int *one(int);
  int two(int);
};
struct S2 {
  long one(double) const;
  static long two(double);
};
struct Two : S1, S2 {
  using S1::one;
  using S1::two;
  using S2::one;
  using S2::two;
  char *two(int) const;
};
struct V {
  static int *v(int, ...);
  int w(int);
  static int *u(int &);
  int *z(int) __restrict;
  int y(int) &;
  int *y(int) &&;
};
struct W : V {
  using V::v;
  long v(int) const;
  using V::w;
  static long *w(int, ...);
  using V::u;
  long u(int &) const;
  using V::z;
  long z(int);
  using V::y;
  static long y(int);
};
W make();
int run(W t, const W o, int n, double x, D d, const D c, L l, Two w, D *p) {
  (void)(d.f(n) > 0);
#pragma omp parallel if (d.f(n) > 0)
  ;
  (void)(d.f(n) > 0);
#pragma acc parallel if (d.f(n) > 0)
  ;
  (void)(c.f(n) > 0);
#pragma omp parallel if (c.f(n) > 0)
  ;
  (void)(c.f(n) > 0);
#pragma acc parallel if (c.f(n) > 0)
  ;
  (void)(d.g(n) > 0);
#pragma omp parallel if (d.g(n) > 0)
  ;
  (void)(d.g(n) > 0);
#pragma acc parallel if (d.g(n) > 0)
  ;
  (void)(c.g(n) > 0);
#pragma omp parallel if (c.g(n) > 0)
  ;
  (void)(c.g(n) > 0);
#pragma acc parallel if (c.g(n) > 0)
  ;
  (void)(D::g(n) > 0);
#pragma omp parallel if (D::g(n) > 0)
  ;
  (void)(D::g(n) > 0);
#pragma acc parallel if (D::g(n) > 0)
  ;
  (void)(d.h(n) != nullptr);
#pragma omp parallel if (d.h(n) != nullptr)
  ;
  (void)(d.h(n) != nullptr);
#pragma acc parallel if (d.h(n) != nullptr)
  ;
  (void)(d.r(n) > 0);
#pragma omp parallel if (d.r(n) > 0)
  ;
  (void)(d.r(n) > 0);
#pragma acc parallel if (d.r(n) > 0)
  ;
  (void)(d.c(n) > 0);
#pragma omp parallel if (d.c(n) > 0)
  ;
  (void)(d.c(n) > 0);
#pragma acc parallel if (d.c(n) > 0)
  ;
  (void)(c.c(n) > 0);
#pragma omp parallel if (c.c(n) > 0)
  ;
  (void)(c.c(n) > 0);
#pragma acc parallel if (c.c(n) > 0)
  ;
  (void)(d.k(n) != nullptr);
#pragma omp parallel if (d.k(n) != nullptr)
  ;
  (void)(d.k(n) != nullptr);
#pragma acc parallel if (d.k(n) != nullptr)
  ;
  (void)(d.m(n, n) > 0);
#pragma omp parallel if (d.m(n, n) > 0)
  ;
  (void)(d.m(n, n) > 0);
#pragma acc parallel if (d.m(n, n) > 0)
  ;
  (void)(d.both(n) > 0);
#pragma omp parallel if (d.both(n) > 0)
  ;
  (void)(d.both(n) > 0);
#pragma acc parallel if (d.both(n) > 0)
  ;
  (void)(c.both(n) > 0);
#pragma omp parallel if (c.both(n) > 0)
  ;
  (void)(c.both(n) > 0);
#pragma acc parallel if (c.both(n) > 0)
  ;
  (void)(D::both(n) > 0);
#pragma omp parallel if (D::both(n) > 0)
  ;
  (void)(D::both(n) > 0);
#pragma acc parallel if (D::both(n) > 0)
  ;
  (void)(d.d2(n) > 0);
#pragma omp parallel if (d.d2(n) > 0)
  ;
  (void)(d.d2(n) > 0);
#pragma acc parallel if (d.d2(n) > 0)
  ;
  (void)(d.t(n) > 0);
#pragma omp parallel if (d.t(n) > 0)
  ;
  (void)(d.t(n) > 0);
#pragma acc parallel if (d.t(n) > 0)
  ;
  (void)(c.vol(n) > 0);
#pragma omp parallel if (c.vol(n) > 0)
  ;
  (void)(c.vol(n) > 0);
#pragma acc parallel if (c.vol(n) > 0)
  ;
  (void)(p->f(n) > 0);
#pragma omp parallel if (p->f(n) > 0)
  ;
  (void)(p->f(n) > 0);
#pragma acc parallel if (p->f(n) > 0)
  ;
  (void)(l.f(n) != nullptr);
#pragma omp parallel if (l.f(n) != nullptr)
  ;
  (void)(l.f(n) != nullptr);
#pragma acc parallel if (l.f(n) != nullptr)
  ;
  (void)(L::f(n) != nullptr);
#pragma omp parallel if (L::f(n) != nullptr)
  ;
  (void)(L::f(n) != nullptr);
#pragma acc parallel if (L::f(n) != nullptr)
  ;
  (void)(w.one(n) != nullptr);
#pragma omp parallel if (w.one(n) != nullptr)
  ;
  (void)(w.one(n) != nullptr);
#pragma acc parallel if (w.one(n) != nullptr)
  ;
  (void)(w.one(x) > 0);
#pragma omp parallel if (w.one(x) > 0)
  ;
  (void)(w.one(x) > 0);
#pragma acc parallel if (w.one(x) > 0)
  ;
  (void)(w.two(x) > 0);
#pragma omp parallel if (w.two(x) > 0)
  ;
  (void)(w.two(x) > 0);
#pragma acc parallel if (w.two(x) > 0)
  ;
  (void)(t.v(n, n) != nullptr);
#pragma omp parallel if (t.v(n, n) != nullptr)
  ;
  (void)(t.v(n, n) != nullptr);
#pragma acc parallel if (t.v(n, n) != nullptr)
  ;
  (void)(t.w(n, n) != nullptr);
#pragma omp parallel if (t.w(n, n) != nullptr)
  ;
  (void)(t.w(n, n) != nullptr);
#pragma acc parallel if (t.w(n, n) != nullptr)
  ;
  (void)(t.u(n) > 0);
#pragma omp parallel if (t.u(n) > 0)
  ;
  (void)(t.u(n) > 0);
#pragma acc parallel if (t.u(n) > 0)
  ;
  (void)(o.u(n) > 0);
#pragma omp parallel if (o.u(n) > 0)
  ;
  (void)(o.u(n) > 0);
#pragma acc parallel if (o.u(n) > 0)
  ;
  (void)(t.z(n) > 0);
#pragma omp parallel if (t.z(n) > 0)
  ;
  (void)(t.z(n) > 0);
#pragma acc parallel if (t.z(n) > 0)
  ;
  (void)(t.y(n) > 0);
#pragma omp parallel if (t.y(n) > 0)
  ;
  (void)(t.y(n) > 0);
#pragma acc parallel if (t.y(n) > 0)
  ;
  (void)(make().y(n) > 0);
#pragma omp parallel if (make().y(n) > 0)
  ;
  (void)(make().y(n) > 0);
#pragma acc parallel if (make().y(n) > 0)
  ;
  (void)(w.two(n) > 0);
#pragma omp parallel if (w.two(n) > 0)
  ;
  (void)(w.two(n) > 0);
#pragma acc parallel if (w.two(n) > 0)
  ;
  return 0;
}
} // namespace hidden_statics

// Functions with "&" or "&&" that hide used ones without it, or that are hidden
namespace hidden_qualifiers {
struct B {
  double *any(const int &);
  int *ref(int) &;
  static int *stat(int);
  long *moved(float);
  int *both(int) &;
  const char *cv(int) const;
};
struct D : B {
  using B::any;
  long any(const int &) &&;
  using B::ref;
  long ref(int);
  using B::stat;
  long stat(int) &&;
  using B::moved;
  short moved(float) &&;
  float *moved(double) volatile;
  using B::both;
  long both(int) &&;
  using B::cv;
  long cv(int) &;
};
struct M : B {};
struct L : M {
  static long any(const int &);
  using M::any;
  long ref(int) const;
  using M::ref;
};
struct N {
  int *from(const int *const *) const &;
  long from(const void *);
  int of(decltype(nullptr));
  int *of(decltype(nullptr), int);
};
D make();
N make_n();
int run(D d, const D c, L l, const L cl, N o, int n, float f, double x) {
  (void)(make().any(n) > 0);
#pragma omp parallel if (make().any(n) > 0)
  ;
  (void)(make().any(n) > 0);
#pragma acc parallel if (make().any(n) > 0)
  ;
  (void)(d.ref(n) > 0);
#pragma omp parallel if (d.ref(n) > 0)
  ;
  (void)(d.ref(n) > 0);
#pragma acc parallel if (d.ref(n) > 0)
  ;
  (void)(make().ref(n) > 0);
#pragma omp parallel if (make().ref(n) > 0)
  ;
  (void)(make().ref(n) > 0);
#pragma acc parallel if (make().ref(n) > 0)
  ;
  (void)(make().stat(n) > 0);
#pragma omp parallel if (make().stat(n) > 0)
  ;
  (void)(make().stat(n) > 0);
#pragma acc parallel if (make().stat(n) > 0)
  ;
  (void)(d.moved(f) != nullptr);
#pragma omp parallel if (d.moved(f) != nullptr)
  ;
  (void)(d.moved(f) != nullptr);
#pragma acc parallel if (d.moved(f) != nullptr)
  ;
  (void)(d.moved(1.5f) != nullptr);
#pragma omp parallel if (d.moved(1.5f) != nullptr)
  ;
  (void)(d.moved(1.5f) != nullptr);
#pragma acc parallel if (d.moved(1.5f) != nullptr)
  ;
  (void)(make().moved(f) > 0);
#pragma omp parallel if (make().moved(f) > 0)
  ;
  (void)(make().moved(f) > 0);
#pragma acc parallel if (make().moved(f) > 0)
  ;
  (void)(d.both(n) != nullptr);
#pragma omp parallel if (d.both(n) != nullptr)
  ;
  (void)(d.both(n) != nullptr);
#pragma acc parallel if (d.both(n) != nullptr)
  ;
  (void)(make().both(n) > 0);
#pragma omp parallel if (make().both(n) > 0)
  ;
  (void)(make().both(n) > 0);
#pragma acc parallel if (make().both(n) > 0)
  ;
  (void)(d.cv(n) > 0);
#pragma omp parallel if (d.cv(n) > 0)
  ;
  (void)(d.cv(n) > 0);
#pragma acc parallel if (d.cv(n) > 0)
  ;
  (void)(c.cv(n) != nullptr);
#pragma omp parallel if (c.cv(n) != nullptr)
  ;
  (void)(c.cv(n) != nullptr);
#pragma acc parallel if (c.cv(n) != nullptr)
  ;
  (void)(l.any(n) > 0);
#pragma omp parallel if (l.any(n) > 0)
  ;
  (void)(l.any(n) > 0);
#pragma acc parallel if (l.any(n) > 0)
  ;
  (void)(cl.any(n) > 0);
#pragma omp parallel if (cl.any(n) > 0)
  ;
  (void)(cl.any(n) > 0);
#pragma acc parallel if (cl.any(n) > 0)
  ;
  (void)(l.ref(n) != nullptr);
#pragma omp parallel if (l.ref(n) != nullptr)
  ;
  (void)(l.ref(n) != nullptr);
#pragma acc parallel if (l.ref(n) != nullptr)
  ;
  (void)(cl.ref(n) > 0);
#pragma omp parallel if (cl.ref(n) > 0)
  ;
  (void)(cl.ref(n) > 0);
#pragma acc parallel if (cl.ref(n) > 0)
  ;
  (void)(make_n().from(nullptr) > 0);
#pragma omp parallel if (make_n().from(nullptr) > 0)
  ;
  (void)(make_n().from(nullptr) > 0);
#pragma acc parallel if (make_n().from(nullptr) > 0)
  ;
  (void)(make_n().from(0) > 0);
#pragma omp parallel if (make_n().from(0) > 0)
  ;
  (void)(make_n().from(0) > 0);
#pragma acc parallel if (make_n().from(0) > 0)
  ;
  (void)(o.of(0) > 0);
#pragma omp parallel if (o.of(0) > 0)
  ;
  (void)(o.of(0) > 0);
#pragma acc parallel if (o.of(0) > 0)
  ;
  (void)(o.of(nullptr) > 0);
#pragma omp parallel if (o.of(nullptr) > 0)
  ;
  (void)(o.of(nullptr) > 0);
#pragma acc parallel if (o.of(nullptr) > 0)
  ;
  (void)(o.of(0, n) != nullptr);
#pragma omp parallel if (o.of(0, n) != nullptr)
  ;
  (void)(o.of(0, n) != nullptr);
#pragma acc parallel if (o.of(0, n) != nullptr)
  ;
  return 0;
}
} // namespace hidden_qualifiers
