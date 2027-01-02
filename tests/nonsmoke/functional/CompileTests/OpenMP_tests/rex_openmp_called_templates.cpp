// Calls of function templates whose instance p3c finds from the arguments
template <typename T, int n = 1> struct Box {
  T item;
  T get() const { return item; }
  operator T() const { return item; }
};
struct Num {
  int v;
  int m() const;
};
template <typename T> T one(T x);
template <typename T> T same(T a, T b);
template <typename T> const T &pick(const T &a, const T &b);
template <typename T> T &ref(T &x);
template <typename T> T &&fwd(T &&x);
template <typename T> T *addr(T &x);
template <typename T> const T *caddr(const T &x);
template <typename T> T deref(T *x);
template <typename T> T first(T (&x)[3]);
template <typename T> long fixed(T x);
template <typename T> Box<T> box(T x);
template <typename T> T unbox(Box<T> x);
template <typename T> Box<T> &same_box(Box<T> &x);
template <typename T, typename U> T left(T x, U y);
template <typename T, typename U> U right(T x, U y);
template <typename T, typename... Us> T head(T x, Us... y);
template <typename T> T with_default(T x, int y = 2);
// default template arguments
template <typename T = double> T value();
template <typename T = double> T given(T x);
template <typename T, typename R = T> R result(T x);
template <typename T, typename R = const T *> R address(T &x);
template <typename R = Num, typename T> R number_of(T x);
template <typename T, typename R> R later(T x);
template <typename T, typename R = long> R later(T x);
template <int n> int size(int (&x)[n]);
template <typename R> R run(R (*f)(int), int x);
template <typename C, typename R> R get(R C::*m, C &x);
int number(int);
// overloaded templates of which one takes the arguments
template <typename T> const T &most(const T &a, const T &b);
template <typename T, typename C> const T &most(const T &a, const T &b, C less);
template <typename T> T most(Box<T> x);
int mixed(Num);
template <typename T> T mixed(T *x);
template <typename T> T mixed(T x, T y);
struct Obj {
  template <typename T> T me(T x) const;
  template <typename T> static T st(T x);
  template <typename T> T over(T x) const;
  template <typename T> T over(T *x, int) const;
  template <typename T> T operator()(T x) const;
  template <typename T> T operator[](T x) const;
};
struct Only {
  template <typename T> T operator()(T x, int y) const;
  long operator()(Num) const;
};
template <typename T> T operator+(Num a, T b);
template <typename T> struct Pair {
  T one, two;
};
template <typename T> Pair<T> operator-(const Pair<T> &a, const Pair<T> &b);
template <typename T> T operator*(const Pair<T> &a, T b);
template <typename T> T operator<<(const Pair<T> &a, T b);
template <typename T> T operator+(const Pair<T> &a);
namespace N {
struct In {
  int x;
};
template <typename T> T in(In, T x);
template <typename T> T nq(T x);
// another template with the same name
template <typename T> struct Box {
  T item;
};
} // namespace N
template <typename T> struct Boxes : Box<int>, N::Box<T> {
  T more;
};
template <typename T> struct Derived : Box<int> {
  T more;
};
template <typename T> T inside(const N::Box<T> &x);
template <typename T> T select(const Box<T> &x);
template <typename T> T *select(const N::Box<T> &x);
template <typename T> T *both(const Box<T> &x, T y);
template <typename T> struct Own {
  T item;
  template <typename U> U own(U x) const;
  template <typename U> static U shared(U x);
  void test(T t, int n, Num num) {
    (void)(one(n));
#pragma omp parallel if (one(n))
    ;
    (void)(one(n));
#pragma acc parallel if (one(n))
    ;
    (void)(one(n) + 1.5);
#pragma omp parallel if (one(n) + 1.5)
    ;
    (void)(one(n) + 1.5);
#pragma acc parallel if (one(n) + 1.5)
    ;
    (void)(same(n, 2));
#pragma omp parallel if (same(n, 2))
    ;
    (void)(same(n, 2));
#pragma acc parallel if (same(n, 2))
    ;
    (void)(most(n, 2));
#pragma omp parallel if (most(n, 2))
    ;
    (void)(most(n, 2));
#pragma acc parallel if (most(n, 2))
    ;
    (void)(num + n);
#pragma omp parallel if (num + n)
    ;
    (void)(num + n);
#pragma acc parallel if (num + n)
    ;
    (void)(one(t));
#pragma omp parallel if (one(t))
    ;
    (void)(one(t));
#pragma acc parallel if (one(t))
    ;
    (void)(one(item));
#pragma omp parallel if (one(item))
    ;
    (void)(one(item));
#pragma acc parallel if (one(item))
    ;
    (void)(own(t));
#pragma omp parallel if (own(t))
    ;
    (void)(own(t));
#pragma acc parallel if (own(t))
    ;
  }
};
int main() {
  Own<int>().test(1, 2, {3});
  int n = 3;
  const int c = 4;
  long l = 5;
  double d = 1.5;
  float f = 1;
  short s = 1;
  char ch = 1;
  int arr[3] = {1, 2, 3};
  int *p = &n;
  const int *q = &n;
  const double cd = 2;
  Box<int> bi{1};
  Box<double> bd{1};
  const Box<long> cbl{1};
  Num num{1};
  Obj obj;
  const Obj cobj{};
  Only only;
  N::In nin{1};
  unsigned u = 1;
  bool flag = true;
  Num *pn = &num;
  Pair<int> pi{1, 2};
  Pair<double> pd{1, 2};
  N::Box<short> ns{1};
  Boxes<short> boxes{};
  Derived<double> derived{};
  (void)(one(n));
#pragma omp parallel if (one(n))
  ;
  (void)(one(n));
#pragma acc parallel if (one(n))
  ;
  (void)(one(c));
#pragma omp parallel if (one(c))
  ;
  (void)(one(c));
#pragma acc parallel if (one(c))
  ;
  (void)(one(d));
#pragma omp parallel if (one(d))
  ;
  (void)(one(d));
#pragma acc parallel if (one(d))
  ;
  (void)(one(1.5f));
#pragma omp parallel if (one(1.5f))
  ;
  (void)(one(1.5f));
#pragma acc parallel if (one(1.5f))
  ;
  (void)(one(p));
#pragma omp parallel if (one(p))
  ;
  (void)(one(p));
#pragma acc parallel if (one(p))
  ;
  (void)(one(q));
#pragma omp parallel if (one(q))
  ;
  (void)(one(q));
#pragma acc parallel if (one(q))
  ;
  (void)(one(*p));
#pragma omp parallel if (one(*p))
  ;
  (void)(one(*p));
#pragma acc parallel if (one(*p))
  ;
  (void)(one(arr));
#pragma omp parallel if (one(arr))
  ;
  (void)(one(arr));
#pragma acc parallel if (one(arr))
  ;
  (void)(one(num).v);
#pragma omp parallel if (one(num).v)
  ;
  (void)(one(num).v);
#pragma acc parallel if (one(num).v)
  ;
  (void)(one(num).m());
#pragma omp parallel if (one(num).m())
  ;
  (void)(one(num).m());
#pragma acc parallel if (one(num).m())
  ;
  (void)(one(pn)->v);
#pragma omp parallel if (one(pn)->v)
  ;
  (void)(one(pn)->v);
#pragma acc parallel if (one(pn)->v)
  ;
  (void)(one(n) + 1);
#pragma omp parallel if (one(n) + 1)
  ;
  (void)(one(n) + 1);
#pragma acc parallel if (one(n) + 1)
  ;
  (void)(one(n) + 1.5);
#pragma omp parallel if (one(n) + 1.5)
  ;
  (void)(one(n) + 1.5);
#pragma acc parallel if (one(n) + 1.5)
  ;
  (void)(one(d) * n);
#pragma omp parallel if (one(d) * n)
  ;
  (void)(one(d) * n);
#pragma acc parallel if (one(d) * n)
  ;
  (void)(one(ch) + ch);
#pragma omp parallel if (one(ch) + ch)
  ;
  (void)(one(ch) + ch);
#pragma acc parallel if (one(ch) + ch)
  ;
  (void)(one(s) << 1);
#pragma omp parallel if (one(s) << 1)
  ;
  (void)(one(s) << 1);
#pragma acc parallel if (one(s) << 1)
  ;
  (void)(-one(s));
#pragma omp parallel if (-one(s))
  ;
  (void)(-one(s));
#pragma acc parallel if (-one(s))
  ;
  (void)(!one(d));
#pragma omp parallel if (!one(d))
  ;
  (void)(!one(d));
#pragma acc parallel if (!one(d))
  ;
  (void)(~one(l));
#pragma omp parallel if (~one(l))
  ;
  (void)(~one(l));
#pragma acc parallel if (~one(l))
  ;
  (void)(*one(p));
#pragma omp parallel if (*one(p))
  ;
  (void)(*one(p));
#pragma acc parallel if (*one(p))
  ;
  (void)(one(p)[1]);
#pragma omp parallel if (one(p)[1])
  ;
  (void)(one(p)[1]);
#pragma acc parallel if (one(p)[1])
  ;
  (void)(one(arr)[1]);
#pragma omp parallel if (one(arr)[1])
  ;
  (void)(one(arr)[1]);
#pragma acc parallel if (one(arr)[1])
  ;
  (void)(one(p) + 1);
#pragma omp parallel if (one(p) + 1)
  ;
  (void)(one(p) + 1);
#pragma acc parallel if (one(p) + 1)
  ;
  (void)(one(p) - q);
#pragma omp parallel if (one(p) - q)
  ;
  (void)(one(p) - q);
#pragma acc parallel if (one(p) - q)
  ;
  (void)(one(n) > 1);
#pragma omp parallel if (one(n) > 1)
  ;
  (void)(one(n) > 1);
#pragma acc parallel if (one(n) > 1)
  ;
  (void)(one(n) ? 1 : 2);
#pragma omp parallel if (one(n) ? 1 : 2)
  ;
  (void)(one(n) ? 1 : 2);
#pragma acc parallel if (one(n) ? 1 : 2)
  ;
  (void)(n ? one(n) : one(d));
#pragma omp parallel if (n ? one(n) : one(d))
  ;
  (void)(n ? one(n) : one(d));
#pragma acc parallel if (n ? one(n) : one(d))
  ;
  (void)(one(one(n)));
#pragma omp parallel if (one(one(n)))
  ;
  (void)(one(one(n)));
#pragma acc parallel if (one(one(n)))
  ;
  (void)(one(one(d) + 1));
#pragma omp parallel if (one(one(d) + 1))
  ;
  (void)(one(one(d) + 1));
#pragma acc parallel if (one(one(d) + 1))
  ;
  (void)((one)(n));
#pragma omp parallel if ((one)(n))
  ;
  (void)((one)(n));
#pragma acc parallel if ((one)(n))
  ;
  (void)(same(n, 1));
#pragma omp parallel if (same(n, 1))
  ;
  (void)(same(n, 1));
#pragma acc parallel if (same(n, 1))
  ;
  (void)(same(n, 1) + 1.5f);
#pragma omp parallel if (same(n, 1) + 1.5f)
  ;
  (void)(same(n, 1) + 1.5f);
#pragma acc parallel if (same(n, 1) + 1.5f)
  ;
  (void)(pick(n, 2));
#pragma omp parallel if (pick(n, 2))
  ;
  (void)(pick(n, 2));
#pragma acc parallel if (pick(n, 2))
  ;
  (void)(pick(n, c));
#pragma omp parallel if (pick(n, c))
  ;
  (void)(pick(n, c));
#pragma acc parallel if (pick(n, c))
  ;
  (void)(pick(d, 2.5) + n);
#pragma omp parallel if (pick(d, 2.5) + n)
  ;
  (void)(pick(d, 2.5) + n);
#pragma acc parallel if (pick(d, 2.5) + n)
  ;
  (void)(&pick(n, c));
#pragma omp parallel if (&pick(n, c))
  ;
  (void)(&pick(n, c));
#pragma acc parallel if (&pick(n, c))
  ;
  (void)(ref(n));
#pragma omp parallel if (ref(n))
  ;
  (void)(ref(n));
#pragma acc parallel if (ref(n))
  ;
  (void)(ref(c));
#pragma omp parallel if (ref(c))
  ;
  (void)(ref(c));
#pragma acc parallel if (ref(c))
  ;
  (void)(ref(n)++);
#pragma omp parallel if (ref(n)++)
  ;
  (void)(ref(n)++);
#pragma acc parallel if (ref(n)++)
  ;
  (void)(++ref(d));
#pragma omp parallel if (++ref(d))
  ;
  (void)(++ref(d));
#pragma acc parallel if (++ref(d))
  ;
  (void)(&ref(n));
#pragma omp parallel if (&ref(n))
  ;
  (void)(&ref(n));
#pragma acc parallel if (&ref(n))
  ;
  (void)(&ref(c));
#pragma omp parallel if (&ref(c))
  ;
  (void)(&ref(c));
#pragma acc parallel if (&ref(c))
  ;
  (void)(fwd(n));
#pragma omp parallel if (fwd(n))
  ;
  (void)(fwd(n));
#pragma acc parallel if (fwd(n))
  ;
  (void)(fwd(c));
#pragma omp parallel if (fwd(c))
  ;
  (void)(fwd(c));
#pragma acc parallel if (fwd(c))
  ;
  (void)(fwd(3));
#pragma omp parallel if (fwd(3))
  ;
  (void)(fwd(3));
#pragma acc parallel if (fwd(3))
  ;
  (void)(fwd(d) + 1);
#pragma omp parallel if (fwd(d) + 1)
  ;
  (void)(fwd(d) + 1);
#pragma acc parallel if (fwd(d) + 1)
  ;
  (void)(&fwd(n));
#pragma omp parallel if (&fwd(n))
  ;
  (void)(&fwd(n));
#pragma acc parallel if (&fwd(n))
  ;
  (void)(addr(n));
#pragma omp parallel if (addr(n))
  ;
  (void)(addr(n));
#pragma acc parallel if (addr(n))
  ;
  (void)(addr(c));
#pragma omp parallel if (addr(c))
  ;
  (void)(addr(c));
#pragma acc parallel if (addr(c))
  ;
  (void)(*addr(d));
#pragma omp parallel if (*addr(d))
  ;
  (void)(*addr(d));
#pragma acc parallel if (*addr(d))
  ;
  (void)(addr(arr));
#pragma omp parallel if (addr(arr))
  ;
  (void)(addr(arr));
#pragma acc parallel if (addr(arr))
  ;
  (void)(addr(p));
#pragma omp parallel if (addr(p))
  ;
  (void)(addr(p));
#pragma acc parallel if (addr(p))
  ;
  (void)(**addr(p));
#pragma omp parallel if (**addr(p))
  ;
  (void)(**addr(p));
#pragma acc parallel if (**addr(p))
  ;
  (void)(caddr(n));
#pragma omp parallel if (caddr(n))
  ;
  (void)(caddr(n));
#pragma acc parallel if (caddr(n))
  ;
  (void)(*caddr(d));
#pragma omp parallel if (*caddr(d))
  ;
  (void)(*caddr(d));
#pragma acc parallel if (*caddr(d))
  ;
  (void)(deref(p));
#pragma omp parallel if (deref(p))
  ;
  (void)(deref(p));
#pragma acc parallel if (deref(p))
  ;
  (void)(deref(q));
#pragma omp parallel if (deref(q))
  ;
  (void)(deref(q));
#pragma acc parallel if (deref(q))
  ;
  (void)(deref(&d));
#pragma omp parallel if (deref(&d))
  ;
  (void)(deref(&d));
#pragma acc parallel if (deref(&d))
  ;
  (void)(deref(arr));
#pragma omp parallel if (deref(arr))
  ;
  (void)(deref(arr));
#pragma acc parallel if (deref(arr))
  ;
  (void)(first(arr));
#pragma omp parallel if (first(arr))
  ;
  (void)(first(arr));
#pragma acc parallel if (first(arr))
  ;
  (void)(fixed(n));
#pragma omp parallel if (fixed(n))
  ;
  (void)(fixed(n));
#pragma acc parallel if (fixed(n))
  ;
  (void)(fixed(n) + 1);
#pragma omp parallel if (fixed(n) + 1)
  ;
  (void)(fixed(n) + 1);
#pragma acc parallel if (fixed(n) + 1)
  ;
  (void)(box(n));
#pragma omp parallel if (box(n))
  ;
  (void)(box(n));
#pragma acc parallel if (box(n))
  ;
  (void)(box(n).item);
#pragma omp parallel if (box(n).item)
  ;
  (void)(box(n).item);
#pragma acc parallel if (box(n).item)
  ;
  (void)(box(d).get());
#pragma omp parallel if (box(d).get())
  ;
  (void)(box(d).get());
#pragma acc parallel if (box(d).get())
  ;
  (void)(unbox(bi));
#pragma omp parallel if (unbox(bi))
  ;
  (void)(unbox(bi));
#pragma acc parallel if (unbox(bi))
  ;
  (void)(unbox(bd));
#pragma omp parallel if (unbox(bd))
  ;
  (void)(unbox(bd));
#pragma acc parallel if (unbox(bd))
  ;
  (void)(same_box(bi).item);
#pragma omp parallel if (same_box(bi).item)
  ;
  (void)(same_box(bi).item);
#pragma acc parallel if (same_box(bi).item)
  ;
  (void)(same_box(bd));
#pragma omp parallel if (same_box(bd))
  ;
  (void)(same_box(bd));
#pragma acc parallel if (same_box(bd))
  ;
  (void)(left(n, d));
#pragma omp parallel if (left(n, d))
  ;
  (void)(left(n, d));
#pragma acc parallel if (left(n, d))
  ;
  (void)(right(n, d));
#pragma omp parallel if (right(n, d))
  ;
  (void)(right(n, d));
#pragma acc parallel if (right(n, d))
  ;
  (void)(right(n, d) + 1);
#pragma omp parallel if (right(n, d) + 1)
  ;
  (void)(right(n, d) + 1);
#pragma acc parallel if (right(n, d) + 1)
  ;
  (void)(head(n));
#pragma omp parallel if (head(n))
  ;
  (void)(head(n));
#pragma acc parallel if (head(n))
  ;
  (void)(head(d, n, p));
#pragma omp parallel if (head(d, n, p))
  ;
  (void)(head(d, n, p));
#pragma acc parallel if (head(d, n, p))
  ;
  (void)(with_default(n));
#pragma omp parallel if (with_default(n))
  ;
  (void)(with_default(n));
#pragma acc parallel if (with_default(n))
  ;
  (void)(with_default(d, 1));
#pragma omp parallel if (with_default(d, 1))
  ;
  (void)(with_default(d, 1));
#pragma acc parallel if (with_default(d, 1))
  ;
  (void)(value());
#pragma omp parallel if (value())
  ;
  (void)(value());
#pragma acc parallel if (value())
  ;
  (void)(value() + n);
#pragma omp parallel if (value() + n)
  ;
  (void)(value() + n);
#pragma acc parallel if (value() + n)
  ;
  (void)(given(n));
#pragma omp parallel if (given(n))
  ;
  (void)(given(n));
#pragma acc parallel if (given(n))
  ;
  (void)(result(n));
#pragma omp parallel if (result(n))
  ;
  (void)(result(n));
#pragma acc parallel if (result(n))
  ;
  (void)(result(f) + 1);
#pragma omp parallel if (result(f) + 1)
  ;
  (void)(result(f) + 1);
#pragma acc parallel if (result(f) + 1)
  ;
  (void)(result(arr));
#pragma omp parallel if (result(arr))
  ;
  (void)(result(arr));
#pragma acc parallel if (result(arr))
  ;
  (void)(address(n));
#pragma omp parallel if (address(n))
  ;
  (void)(address(n));
#pragma acc parallel if (address(n))
  ;
  (void)(*address(d));
#pragma omp parallel if (*address(d))
  ;
  (void)(*address(d));
#pragma acc parallel if (*address(d))
  ;
  (void)(number_of(d));
#pragma omp parallel if (number_of(d))
  ;
  (void)(number_of(d));
#pragma acc parallel if (number_of(d))
  ;
  (void)(number_of(n).v);
#pragma omp parallel if (number_of(n).v)
  ;
  (void)(number_of(n).v);
#pragma acc parallel if (number_of(n).v)
  ;
  (void)(later(n));
#pragma omp parallel if (later(n))
  ;
  (void)(later(n));
#pragma acc parallel if (later(n))
  ;
  (void)(later(ch) + ch);
#pragma omp parallel if (later(ch) + ch)
  ;
  (void)(later(ch) + ch);
#pragma acc parallel if (later(ch) + ch)
  ;
  (void)(size(arr));
#pragma omp parallel if (size(arr))
  ;
  (void)(size(arr));
#pragma acc parallel if (size(arr))
  ;
  (void)(run(number, n));
#pragma omp parallel if (run(number, n))
  ;
  (void)(run(number, n));
#pragma acc parallel if (run(number, n))
  ;
  (void)(run(&number, n));
#pragma omp parallel if (run(&number, n))
  ;
  (void)(run(&number, n));
#pragma acc parallel if (run(&number, n))
  ;
  (void)(get(&Num::v, num));
#pragma omp parallel if (get(&Num::v, num))
  ;
  (void)(get(&Num::v, num));
#pragma acc parallel if (get(&Num::v, num))
  ;
  (void)(most(n, 1));
#pragma omp parallel if (most(n, 1))
  ;
  (void)(most(n, 1));
#pragma acc parallel if (most(n, 1))
  ;
  (void)(most(d, 1.5) + n);
#pragma omp parallel if (most(d, 1.5) + n)
  ;
  (void)(most(d, 1.5) + n);
#pragma acc parallel if (most(d, 1.5) + n)
  ;
  (void)(most(bi));
#pragma omp parallel if (most(bi))
  ;
  (void)(most(bi));
#pragma acc parallel if (most(bi))
  ;
  (void)(mixed(p));
#pragma omp parallel if (mixed(p))
  ;
  (void)(mixed(p));
#pragma acc parallel if (mixed(p))
  ;
  (void)(mixed(n, 2));
#pragma omp parallel if (mixed(n, 2))
  ;
  (void)(mixed(n, 2));
#pragma acc parallel if (mixed(n, 2))
  ;
  (void)(mixed(num));
#pragma omp parallel if (mixed(num))
  ;
  (void)(mixed(num));
#pragma acc parallel if (mixed(num))
  ;
  (void)(obj.me(n));
#pragma omp parallel if (obj.me(n))
  ;
  (void)(obj.me(n));
#pragma acc parallel if (obj.me(n))
  ;
  (void)(obj.me(d) + 1);
#pragma omp parallel if (obj.me(d) + 1)
  ;
  (void)(obj.me(d) + 1);
#pragma acc parallel if (obj.me(d) + 1)
  ;
  (void)(cobj.me(l));
#pragma omp parallel if (cobj.me(l))
  ;
  (void)(cobj.me(l));
#pragma acc parallel if (cobj.me(l))
  ;
  (void)((&obj)->me(ch));
#pragma omp parallel if ((&obj)->me(ch))
  ;
  (void)((&obj)->me(ch));
#pragma acc parallel if ((&obj)->me(ch))
  ;
  (void)(obj.st(n));
#pragma omp parallel if (obj.st(n))
  ;
  (void)(obj.st(n));
#pragma acc parallel if (obj.st(n))
  ;
  (void)(Obj::st(d));
#pragma omp parallel if (Obj::st(d))
  ;
  (void)(Obj::st(d));
#pragma acc parallel if (Obj::st(d))
  ;
  (void)(obj.over(n));
#pragma omp parallel if (obj.over(n))
  ;
  (void)(obj.over(n));
#pragma acc parallel if (obj.over(n))
  ;
  (void)(obj.over(d) + 1);
#pragma omp parallel if (obj.over(d) + 1)
  ;
  (void)(obj.over(d) + 1);
#pragma acc parallel if (obj.over(d) + 1)
  ;
  (void)(obj.over(p, 1));
#pragma omp parallel if (obj.over(p, 1))
  ;
  (void)(obj.over(p, 1));
#pragma acc parallel if (obj.over(p, 1))
  ;
  (void)(obj(n));
#pragma omp parallel if (obj(n))
  ;
  (void)(obj(n));
#pragma acc parallel if (obj(n))
  ;
  (void)(obj(d) + n);
#pragma omp parallel if (obj(d) + n)
  ;
  (void)(obj(d) + n);
#pragma acc parallel if (obj(d) + n)
  ;
  (void)(obj[n]);
#pragma omp parallel if (obj[n])
  ;
  (void)(obj[n]);
#pragma acc parallel if (obj[n])
  ;
  (void)(obj[d]);
#pragma omp parallel if (obj[d])
  ;
  (void)(obj[d]);
#pragma acc parallel if (obj[d])
  ;
  (void)(only(d, 1));
#pragma omp parallel if (only(d, 1))
  ;
  (void)(only(d, 1));
#pragma acc parallel if (only(d, 1))
  ;
  (void)(only(num));
#pragma omp parallel if (only(num))
  ;
  (void)(only(num));
#pragma acc parallel if (only(num))
  ;
  (void)(num + n);
#pragma omp parallel if (num + n)
  ;
  (void)(num + n);
#pragma acc parallel if (num + n)
  ;
  (void)(num + d);
#pragma omp parallel if (num + d)
  ;
  (void)(num + d);
#pragma acc parallel if (num + d)
  ;
  (void)((num + d) * 2);
#pragma omp parallel if ((num + d) * 2)
  ;
  (void)((num + d) * 2);
#pragma acc parallel if ((num + d) * 2)
  ;
  (void)((pi - pi).one);
#pragma omp parallel if ((pi - pi).one)
  ;
  (void)((pi - pi).one);
#pragma acc parallel if ((pi - pi).one)
  ;
  (void)(pd * 2.5);
#pragma omp parallel if (pd * 2.5)
  ;
  (void)(pd * 2.5);
#pragma acc parallel if (pd * 2.5)
  ;
  (void)(pi << 2);
#pragma omp parallel if (pi << 2)
  ;
  (void)(pi << 2);
#pragma acc parallel if (pi << 2)
  ;
  (void)(+pi);
#pragma omp parallel if (+pi)
  ;
  (void)(+pi);
#pragma acc parallel if (+pi)
  ;
  (void)(+pd * n);
#pragma omp parallel if (+pd * n)
  ;
  (void)(+pd * n);
#pragma acc parallel if (+pd * n)
  ;
  (void)(one(pi).two);
#pragma omp parallel if (one(pi).two)
  ;
  (void)(one(pi).two);
#pragma acc parallel if (one(pi).two)
  ;
  (void)(N::in(nin, n));
#pragma omp parallel if (N::in(nin, n))
  ;
  (void)(N::in(nin, n));
#pragma acc parallel if (N::in(nin, n))
  ;
  (void)(in(nin, d));
#pragma omp parallel if (in(nin, d))
  ;
  (void)(in(nin, d));
#pragma acc parallel if (in(nin, d))
  ;
  (void)(N::nq(n));
#pragma omp parallel if (N::nq(n))
  ;
  (void)(N::nq(n));
#pragma acc parallel if (N::nq(n))
  ;
  (void)(N::nq(d) + 1);
#pragma omp parallel if (N::nq(d) + 1)
  ;
  (void)(N::nq(d) + 1);
#pragma acc parallel if (N::nq(d) + 1)
  ;
  (void)(select(bi));
#pragma omp parallel if (select(bi))
  ;
  (void)(select(bi));
#pragma acc parallel if (select(bi))
  ;
  (void)(select(ns));
#pragma omp parallel if (select(ns))
  ;
  (void)(select(ns));
#pragma acc parallel if (select(ns))
  ;
  (void)(select(derived));
#pragma omp parallel if (select(derived))
  ;
  (void)(select(derived));
#pragma acc parallel if (select(derived))
  ;
  (void)(inside(boxes));
#pragma omp parallel if (inside(boxes))
  ;
  (void)(inside(boxes));
#pragma acc parallel if (inside(boxes))
  ;
  (void)(both(derived, 1));
#pragma omp parallel if (both(derived, 1))
  ;
  (void)(both(derived, 1));
#pragma acc parallel if (both(derived, 1))
  ;
}
