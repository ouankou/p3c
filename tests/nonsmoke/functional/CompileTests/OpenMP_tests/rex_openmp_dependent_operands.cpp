// Expressions in templates whose meaning depends on the parameters
int over(int);
long over(double);
int one(int);
template <typename T> T twice(T t) { return t + t; }
namespace N {
int single(int);
int pair(int);
long pair(long);
template <typename T> int tmpl(T);
namespace M {
long deep(int);
long deep(long);
} // namespace M
} // namespace N
enum Color { red, green };
template <typename T> struct Box {
  typedef T type;
  static int count;
  T value;
  T get() const;
  int size(int) const;
  T data[4];
  T *next;
  int operator()(int);
};
struct Traits {
  typedef int type;
  enum { value = 3 };
  static int get(int);
  static int limit;
};
template <typename T, class R, int K>
int f(T n, T *p, Box<T> b, Box<T> *q, R r, const T &c, int i, T a[]) {
  auto w = n + 1;
  (void)(n > 0);
#pragma omp parallel if (n > 0)
  ;
  (void)(n > 0);
#pragma acc parallel if (n > 0)
  ;
  (void)(n + 1);
#pragma omp parallel if (n + 1)
  ;
  (void)(n + 1);
#pragma acc parallel if (n + 1)
  ;
  (void)(1 + n);
#pragma omp parallel if (1 + n)
  ;
  (void)(1 + n);
#pragma acc parallel if (1 + n)
  ;
  (void)(n + n > i);
#pragma omp parallel if (n + n > i)
  ;
  (void)(n + n > i);
#pragma acc parallel if (n + n > i)
  ;
  (void)(-n);
#pragma omp parallel if (-n)
  ;
  (void)(-n);
#pragma acc parallel if (-n)
  ;
  (void)(!n);
#pragma omp parallel if (!n)
  ;
  (void)(!n);
#pragma acc parallel if (!n)
  ;
  (void)(~n);
#pragma omp parallel if (~n)
  ;
  (void)(~n);
#pragma acc parallel if (~n)
  ;
  (void)(n && i);
#pragma omp parallel if (n && i)
  ;
  (void)(n && i);
#pragma acc parallel if (n && i)
  ;
  (void)(i || n);
#pragma omp parallel if (i || n)
  ;
  (void)(i || n);
#pragma acc parallel if (i || n)
  ;
  (void)(n ? i : 2);
#pragma omp parallel if (n ? i : 2)
  ;
  (void)(n ? i : 2);
#pragma acc parallel if (n ? i : 2)
  ;
  (void)(i ? n : c);
#pragma omp parallel if (i ? n : c)
  ;
  (void)(i ? n : c);
#pragma acc parallel if (i ? n : c)
  ;
  (void)(i ? n : 1);
#pragma omp parallel if (i ? n : 1)
  ;
  (void)(i ? n : 1);
#pragma acc parallel if (i ? n : 1)
  ;
  (void)(p[1]);
#pragma omp parallel if (p[1])
  ;
  (void)(p[1]);
#pragma acc parallel if (p[1])
  ;
  (void)(p + n);
#pragma omp parallel if (p + n)
  ;
  (void)(p + n);
#pragma acc parallel if (p + n)
  ;
  (void)(*p);
#pragma omp parallel if (*p)
  ;
  (void)(*p);
#pragma acc parallel if (*p)
  ;
  (void)(p[i] + 1);
#pragma omp parallel if (p[i] + 1)
  ;
  (void)(p[i] + 1);
#pragma acc parallel if (p[i] + 1)
  ;
  (void)(&n);
#pragma omp parallel if (&n)
  ;
  (void)(&n);
#pragma acc parallel if (&n)
  ;
  (void)(a[2]);
#pragma omp parallel if (a[2])
  ;
  (void)(a[2]);
#pragma acc parallel if (a[2])
  ;
  (void)(i[p]);
#pragma omp parallel if (i[p])
  ;
  (void)(i[p]);
#pragma acc parallel if (i[p])
  ;
  (void)(c * 2);
#pragma omp parallel if (c * 2)
  ;
  (void)(c * 2);
#pragma acc parallel if (c * 2)
  ;
  (void)(n << 1);
#pragma omp parallel if (n << 1)
  ;
  (void)(n << 1);
#pragma acc parallel if (n << 1)
  ;
  (void)(n & 1);
#pragma omp parallel if (n & 1)
  ;
  (void)(n & 1);
#pragma acc parallel if (n & 1)
  ;
  (void)(w);
#pragma omp parallel if (w)
  ;
  (void)(w);
#pragma acc parallel if (w)
  ;
  (void)(w + 1);
#pragma omp parallel if (w + 1)
  ;
  (void)(w + 1);
#pragma acc parallel if (w + 1)
  ;
  (void)((n));
#pragma omp parallel if ((n))
  ;
  (void)((n));
#pragma acc parallel if ((n))
  ;
  (void)((int)n);
#pragma omp parallel if ((int)n)
  ;
  (void)((int)n);
#pragma acc parallel if ((int)n)
  ;
  (void)((T)i);
#pragma omp parallel if ((T)i)
  ;
  (void)((T)i);
#pragma acc parallel if ((T)i)
  ;
  (void)(T(i));
#pragma omp parallel if (T(i))
  ;
  (void)(T(i));
#pragma acc parallel if (T(i))
  ;
  (void)(T(n));
#pragma omp parallel if (T(n))
  ;
  (void)(T(n));
#pragma acc parallel if (T(n))
  ;
  (void)(T{n});
#pragma omp parallel if (T{n})
  ;
  (void)(T{n});
#pragma acc parallel if (T{n})
  ;
  (void)(int(n));
#pragma omp parallel if (int(n))
  ;
  (void)(int(n));
#pragma acc parallel if (int(n))
  ;
  (void)(static_cast<int>(n));
#pragma omp parallel if (static_cast<int>(n))
  ;
  (void)(static_cast<int>(n));
#pragma acc parallel if (static_cast<int>(n))
  ;
  (void)(static_cast<T>(i));
#pragma omp parallel if (static_cast<T>(i))
  ;
  (void)(static_cast<T>(i));
#pragma acc parallel if (static_cast<T>(i))
  ;
  (void)((T)n);
#pragma omp parallel if ((T)n)
  ;
  (void)((T)n);
#pragma acc parallel if ((T)n)
  ;
  (void)(sizeof(T));
#pragma omp parallel if (sizeof(T))
  ;
  (void)(sizeof(T));
#pragma acc parallel if (sizeof(T))
  ;
  (void)(sizeof n);
#pragma omp parallel if (sizeof n)
  ;
  (void)(sizeof n);
#pragma acc parallel if (sizeof n)
  ;
  (void)(sizeof(n + 1));
#pragma omp parallel if (sizeof(n + 1))
  ;
  (void)(sizeof(n + 1));
#pragma acc parallel if (sizeof(n + 1))
  ;
  (void)(alignof(T));
#pragma omp parallel if (alignof(T))
  ;
  (void)(alignof(T));
#pragma acc parallel if (alignof(T))
  ;
  (void)(K);
#pragma omp parallel if (K)
  ;
  (void)(K);
#pragma acc parallel if (K)
  ;
  (void)(K + 1);
#pragma omp parallel if (K + 1)
  ;
  (void)(K + 1);
#pragma acc parallel if (K + 1)
  ;
  (void)(n + K);
#pragma omp parallel if (n + K)
  ;
  (void)(n + K);
#pragma acc parallel if (n + K)
  ;
  (void)(b.value);
#pragma omp parallel if (b.value)
  ;
  (void)(b.value);
#pragma acc parallel if (b.value)
  ;
  (void)(b.value + 1);
#pragma omp parallel if (b.value + 1)
  ;
  (void)(b.value + 1);
#pragma acc parallel if (b.value + 1)
  ;
  (void)(b.get());
#pragma omp parallel if (b.get())
  ;
  (void)(b.get());
#pragma acc parallel if (b.get())
  ;
  (void)(b.size(1));
#pragma omp parallel if (b.size(1))
  ;
  (void)(b.size(1));
#pragma acc parallel if (b.size(1))
  ;
  (void)(b.size(n));
#pragma omp parallel if (b.size(n))
  ;
  (void)(b.size(n));
#pragma acc parallel if (b.size(n))
  ;
  (void)(b.data[1]);
#pragma omp parallel if (b.data[1])
  ;
  (void)(b.data[1]);
#pragma acc parallel if (b.data[1])
  ;
  (void)(b.data[n]);
#pragma omp parallel if (b.data[n])
  ;
  (void)(b.data[n]);
#pragma acc parallel if (b.data[n])
  ;
  (void)(b.next->value);
#pragma omp parallel if (b.next->value)
  ;
  (void)(b.next->value);
#pragma acc parallel if (b.next->value)
  ;
  (void)(b(i));
#pragma omp parallel if (b(i))
  ;
  (void)(b(i));
#pragma acc parallel if (b(i))
  ;
  (void)(q->value);
#pragma omp parallel if (q->value)
  ;
  (void)(q->value);
#pragma acc parallel if (q->value)
  ;
  (void)(q->get());
#pragma omp parallel if (q->get())
  ;
  (void)(q->get());
#pragma acc parallel if (q->get())
  ;
  (void)(q[1].value);
#pragma omp parallel if (q[1].value)
  ;
  (void)(q[1].value);
#pragma acc parallel if (q[1].value)
  ;
  (void)((*q).value);
#pragma omp parallel if ((*q).value)
  ;
  (void)((*q).value);
#pragma acc parallel if ((*q).value)
  ;
  (void)((&b)->value);
#pragma omp parallel if ((&b)->value)
  ;
  (void)((&b)->value);
#pragma acc parallel if ((&b)->value)
  ;
  (void)(over(n));
#pragma omp parallel if (over(n))
  ;
  (void)(over(n));
#pragma acc parallel if (over(n))
  ;
  (void)(over(1));
#pragma omp parallel if (over(1))
  ;
  (void)(over(1));
#pragma acc parallel if (over(1))
  ;
  (void)(over(i));
#pragma omp parallel if (over(i))
  ;
  (void)(over(i));
#pragma acc parallel if (over(i))
  ;
  (void)(over(n) + 1);
#pragma omp parallel if (over(n) + 1)
  ;
  (void)(over(n) + 1);
#pragma acc parallel if (over(n) + 1)
  ;
  (void)(over(n + 1));
#pragma omp parallel if (over(n + 1))
  ;
  (void)(over(n + 1));
#pragma acc parallel if (over(n + 1))
  ;
  (void)(over(b.value));
#pragma omp parallel if (over(b.value))
  ;
  (void)(over(b.value));
#pragma acc parallel if (over(b.value))
  ;
  (void)(one(n));
#pragma omp parallel if (one(n))
  ;
  (void)(one(n));
#pragma acc parallel if (one(n))
  ;
  (void)(one(i));
#pragma omp parallel if (one(i))
  ;
  (void)(one(i));
#pragma acc parallel if (one(i))
  ;
  (void)(N::single(1));
#pragma omp parallel if (N::single(1))
  ;
  (void)(N::single(1));
#pragma acc parallel if (N::single(1))
  ;
  (void)(N::pair(n));
#pragma omp parallel if (N::pair(n))
  ;
  (void)(N::pair(n));
#pragma acc parallel if (N::pair(n))
  ;
  (void)(N::pair(1L));
#pragma omp parallel if (N::pair(1L))
  ;
  (void)(N::pair(1L));
#pragma acc parallel if (N::pair(1L))
  ;
  (void)(N::M::deep(n));
#pragma omp parallel if (N::M::deep(n))
  ;
  (void)(N::M::deep(n));
#pragma acc parallel if (N::M::deep(n))
  ;
  (void)(::N::M::deep(n));
#pragma omp parallel if (::N::M::deep(n))
  ;
  (void)(::N::M::deep(n));
#pragma acc parallel if (::N::M::deep(n))
  ;
  (void)(N::tmpl(n));
#pragma omp parallel if (N::tmpl(n))
  ;
  (void)(N::tmpl(n));
#pragma acc parallel if (N::tmpl(n))
  ;
  (void)(twice(n));
#pragma omp parallel if (twice(n))
  ;
  (void)(twice(n));
#pragma acc parallel if (twice(n))
  ;
  (void)(twice<T>(n));
#pragma omp parallel if (twice<T>(n))
  ;
  (void)(twice<T>(n));
#pragma acc parallel if (twice<T>(n))
  ;
  (void)(twice<T>(3));
#pragma omp parallel if (twice<T>(3))
  ;
  (void)(twice<T>(3));
#pragma acc parallel if (twice<T>(3))
  ;
  (void)(twice<int>(n));
#pragma omp parallel if (twice<int>(n))
  ;
  (void)(twice<int>(n));
#pragma acc parallel if (twice<int>(n))
  ;
  (void)(N::tmpl<T>(n));
#pragma omp parallel if (N::tmpl<T>(n))
  ;
  (void)(N::tmpl<T>(n));
#pragma acc parallel if (N::tmpl<T>(n))
  ;
  (void)(N::tmpl<T>(3));
#pragma omp parallel if (N::tmpl<T>(3))
  ;
  (void)(N::tmpl<T>(3));
#pragma acc parallel if (N::tmpl<T>(3))
  ;
  (void)(::over(n));
#pragma omp parallel if (::over(n))
  ;
  (void)(::over(n));
#pragma acc parallel if (::over(n))
  ;
  (void)(R::value);
#pragma omp parallel if (R::value)
  ;
  (void)(R::value);
#pragma acc parallel if (R::value)
  ;
  (void)(R::get(n));
#pragma omp parallel if (R::get(n))
  ;
  (void)(R::get(n));
#pragma acc parallel if (R::get(n))
  ;
  (void)(R::get(1));
#pragma omp parallel if (R::get(1))
  ;
  (void)(R::get(1));
#pragma acc parallel if (R::get(1))
  ;
  (void)(R::limit);
#pragma omp parallel if (R::limit)
  ;
  (void)(R::limit);
#pragma acc parallel if (R::limit)
  ;
  (void)(R::limit + n);
#pragma omp parallel if (R::limit + n)
  ;
  (void)(R::limit + n);
#pragma acc parallel if (R::limit + n)
  ;
  (void)(Box<T>::count);
#pragma omp parallel if (Box<T>::count)
  ;
  (void)(Box<T>::count);
#pragma acc parallel if (Box<T>::count)
  ;
  (void)(Box<T>::count + 1);
#pragma omp parallel if (Box<T>::count + 1)
  ;
  (void)(Box<T>::count + 1);
#pragma acc parallel if (Box<T>::count + 1)
  ;
  (void)(Box<int>::count);
#pragma omp parallel if (Box<int>::count)
  ;
  (void)(Box<int>::count);
#pragma acc parallel if (Box<int>::count)
  ;
  (void)(::Box<T>::count);
#pragma omp parallel if (::Box<T>::count)
  ;
  (void)(::Box<T>::count);
#pragma acc parallel if (::Box<T>::count)
  ;
  (void)(sizeof(typename Box<T>::type));
#pragma omp parallel if (sizeof(typename Box<T>::type))
  ;
  (void)(sizeof(typename Box<T>::type));
#pragma acc parallel if (sizeof(typename Box<T>::type))
  ;
  (void)(sizeof(typename R::type));
#pragma omp parallel if (sizeof(typename R::type))
  ;
  (void)(sizeof(typename R::type));
#pragma acc parallel if (sizeof(typename R::type))
  ;
  (void)(sizeof(Box<T>));
#pragma omp parallel if (sizeof(Box<T>))
  ;
  (void)(sizeof(Box<T>));
#pragma acc parallel if (sizeof(Box<T>))
  ;
  (void)((typename R::type)n);
#pragma omp parallel if ((typename R::type)n)
  ;
  (void)((typename R::type)n);
#pragma acc parallel if ((typename R::type)n)
  ;
  (void)(typename R::type(n));
#pragma omp parallel if (typename R::type(n))
  ;
  (void)(typename R::type(n));
#pragma acc parallel if (typename R::type(n))
  ;
  (void)(static_cast<typename R::type>(n));
#pragma omp parallel if (static_cast<typename R::type>(n))
  ;
  (void)(static_cast<typename R::type>(n));
#pragma acc parallel if (static_cast<typename R::type>(n))
  ;
  (void)(static_cast<typename Box<T>::type>(i));
#pragma omp parallel if (static_cast<typename Box<T>::type>(i))
  ;
  (void)(static_cast<typename Box<T>::type>(i));
#pragma acc parallel if (static_cast<typename Box<T>::type>(i))
  ;
  (void)((typename R::type)3 + 1);
#pragma omp parallel if ((typename R::type)3 + 1)
  ;
  (void)((typename R::type)3 + 1);
#pragma acc parallel if ((typename R::type)3 + 1)
  ;
  (void)(r.member);
#pragma omp parallel if (r.member)
  ;
  (void)(r.member);
#pragma acc parallel if (r.member)
  ;
  (void)(r.member + 1);
#pragma omp parallel if (r.member + 1)
  ;
  (void)(r.member + 1);
#pragma acc parallel if (r.member + 1)
  ;
  (void)(r.call(n));
#pragma omp parallel if (r.call(n))
  ;
  (void)(r.call(n));
#pragma acc parallel if (r.call(n))
  ;
  (void)(r.call(1, i));
#pragma omp parallel if (r.call(1, i))
  ;
  (void)(r.call(1, i));
#pragma acc parallel if (r.call(1, i))
  ;
  (void)(r.inner.deep);
#pragma omp parallel if (r.inner.deep)
  ;
  (void)(r.inner.deep);
#pragma acc parallel if (r.inner.deep)
  ;
  (void)(r.call(1).deep);
#pragma omp parallel if (r.call(1).deep)
  ;
  (void)(r.call(1).deep);
#pragma acc parallel if (r.call(1).deep)
  ;
  (void)(r(i));
#pragma omp parallel if (r(i))
  ;
  (void)(r(i));
#pragma acc parallel if (r(i))
  ;
  (void)(r[i]);
#pragma omp parallel if (r[i])
  ;
  (void)(r[i]);
#pragma acc parallel if (r[i])
  ;
  (void)(n == red);
#pragma omp parallel if (n == red)
  ;
  (void)(n == red);
#pragma acc parallel if (n == red)
  ;
  (void)(green + n);
#pragma omp parallel if (green + n)
  ;
  (void)(green + n);
#pragma acc parallel if (green + n)
  ;
  return 0;
}

namespace members {
template <typename T> struct Base {
  T value;
  T get(T);
  int plain;
};
struct Known {
  int known;
  int call(int);
  int more(int);
  long more(double);
};
template <typename T> struct Smart {
  T *operator->() const;
  T &operator*() const;
};
template <typename T, int K> struct Own : Base<T>, Known {
  T mine;
  T mineget(T);
  int over(int);
  long over(double);
  static int s(int);
  static long s(double);
  template <typename U> U tmpl(U);
  template <typename U> int fixed(U);
  int list[4];
  int in(T n, Smart<T> smart, Smart<Known> smarter, Own<T, K> other, Own own,
         Own<T *, K> far, Own<T, 3> three, Known k) {
    (void)(this->value);
#pragma omp parallel if (this->value)
    ;
    (void)(this->value);
#pragma acc parallel if (this->value)
    ;
    (void)(this->plain + 1);
#pragma omp parallel if (this->plain + 1)
    ;
    (void)(this->plain + 1);
#pragma acc parallel if (this->plain + 1)
    ;
    (void)(this->get(n));
#pragma omp parallel if (this->get(n))
    ;
    (void)(this->get(n));
#pragma acc parallel if (this->get(n))
    ;
    (void)(known);
#pragma omp parallel if (known)
    ;
    (void)(known);
#pragma acc parallel if (known)
    ;
    (void)(more(n));
#pragma omp parallel if (more(n))
    ;
    (void)(more(n));
#pragma acc parallel if (more(n))
    ;
    (void)(mine);
#pragma omp parallel if (mine)
    ;
    (void)(mine);
#pragma acc parallel if (mine)
    ;
    (void)(mine + 1);
#pragma omp parallel if (mine + 1)
    ;
    (void)(mine + 1);
#pragma acc parallel if (mine + 1)
    ;
    (void)(list[1]);
#pragma omp parallel if (list[1])
    ;
    (void)(list[1]);
#pragma acc parallel if (list[1])
    ;
    (void)((*this).mine);
#pragma omp parallel if ((*this).mine)
    ;
    (void)((*this).mine);
#pragma acc parallel if ((*this).mine)
    ;
    (void)(other.mine);
#pragma omp parallel if (other.mine)
    ;
    (void)(other.mine);
#pragma acc parallel if (other.mine)
    ;
    (void)(other.value);
#pragma omp parallel if (other.value)
    ;
    (void)(other.value);
#pragma acc parallel if (other.value)
    ;
    (void)(own.mine);
#pragma omp parallel if (own.mine)
    ;
    (void)(own.mine);
#pragma acc parallel if (own.mine)
    ;
    (void)(far.mine);
#pragma omp parallel if (far.mine)
    ;
    (void)(far.mine);
#pragma acc parallel if (far.mine)
    ;
    (void)(three.mine);
#pragma omp parallel if (three.mine)
    ;
    (void)(three.mine);
#pragma acc parallel if (three.mine)
    ;
    (void)(three.list[1]);
#pragma omp parallel if (three.list[1])
    ;
    (void)(three.list[1]);
#pragma acc parallel if (three.list[1])
    ;
    (void)(over(n));
#pragma omp parallel if (over(n))
    ;
    (void)(over(n));
#pragma acc parallel if (over(n))
    ;
    (void)(this->over(n));
#pragma omp parallel if (this->over(n))
    ;
    (void)(this->over(n));
#pragma acc parallel if (this->over(n))
    ;
    (void)(s(n));
#pragma omp parallel if (s(n))
    ;
    (void)(s(n));
#pragma acc parallel if (s(n))
    ;
    (void)(Own<T, K>::s(n));
#pragma omp parallel if (Own<T, K>::s(n))
    ;
    (void)(Own<T, K>::s(n));
#pragma acc parallel if (Own<T, K>::s(n))
    ;
    (void)(Own<T *, K>::s(1));
#pragma omp parallel if (Own<T *, K>::s(1))
    ;
    (void)(Own<T *, K>::s(1));
#pragma acc parallel if (Own<T *, K>::s(1))
    ;
    (void)(tmpl(n));
#pragma omp parallel if (tmpl(n))
    ;
    (void)(tmpl(n));
#pragma acc parallel if (tmpl(n))
    ;
    (void)(fixed(n));
#pragma omp parallel if (fixed(n))
    ;
    (void)(fixed(n));
#pragma acc parallel if (fixed(n))
    ;
    (void)(own.over(n));
#pragma omp parallel if (own.over(n))
    ;
    (void)(own.over(n));
#pragma acc parallel if (own.over(n))
    ;
    (void)(k.more(n));
#pragma omp parallel if (k.more(n))
    ;
    (void)(k.more(n));
#pragma acc parallel if (k.more(n))
    ;
    (void)(k.more(1));
#pragma omp parallel if (k.more(1))
    ;
    (void)(k.more(1));
#pragma acc parallel if (k.more(1))
    ;
    (void)(smart->x);
#pragma omp parallel if (smart->x)
    ;
    (void)(smart->x);
#pragma acc parallel if (smart->x)
    ;
    (void)(smart->f(n));
#pragma omp parallel if (smart->f(n))
    ;
    (void)(smart->f(n));
#pragma acc parallel if (smart->f(n))
    ;
    (void)((*smart).x);
#pragma omp parallel if ((*smart).x)
    ;
    (void)((*smart).x);
#pragma acc parallel if ((*smart).x)
    ;
    (void)(smarter->known);
#pragma omp parallel if (smarter->known)
    ;
    (void)(smarter->known);
#pragma acc parallel if (smarter->known)
    ;
    (void)(K);
#pragma omp parallel if (K)
    ;
    (void)(K);
#pragma acc parallel if (K)
    ;
    (void)(this);
#pragma omp parallel if (this)
    ;
    (void)(this);
#pragma acc parallel if (this)
    ;
    return 0;
  }
  static int out(T n) {
    (void)(s(n));
#pragma omp parallel if (s(n))
    ;
    (void)(s(n));
#pragma acc parallel if (s(n))
    ;
    return 0;
  }
};
struct Plain {
  int over(int);
  long over(double);
  int one(int);
  template <typename U> U tmpl(U);
  static int s(int);
  static long s(double);
  template <typename U> int in(U n, Plain p) {
    (void)(over(n));
#pragma omp parallel if (over(n))
    ;
    (void)(over(n));
#pragma acc parallel if (over(n))
    ;
    (void)(this->over(n));
#pragma omp parallel if (this->over(n))
    ;
    (void)(this->over(n));
#pragma acc parallel if (this->over(n))
    ;
    (void)(Plain::s(n));
#pragma omp parallel if (Plain::s(n))
    ;
    (void)(Plain::s(n));
#pragma acc parallel if (Plain::s(n))
    ;
    (void)(tmpl(n));
#pragma omp parallel if (tmpl(n))
    ;
    (void)(tmpl(n));
#pragma acc parallel if (tmpl(n))
    ;
    (void)(p.over(n));
#pragma omp parallel if (p.over(n))
    ;
    (void)(p.over(n));
#pragma acc parallel if (p.over(n))
    ;
    (void)(p.tmpl(n));
#pragma omp parallel if (p.tmpl(n))
    ;
    (void)(p.tmpl(n));
#pragma acc parallel if (p.tmpl(n))
    ;
    return 0;
  }
};
} // namespace members
