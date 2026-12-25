// A pointer to member names two types, its class and what it points to.  Each
// keeps the qualifier and keyword that the source writes at that place.
namespace N {
struct S {
  int v;
};
template <class T> struct B {
  typedef T type;
  T v;
};
} // namespace N
struct S {
  int q;
};
struct rex_x {
  int v;
};
void rex_x(int);
struct C {
  int a;
  const N::S *b;
  N::S g(int);
  ::N::S h;
  struct rex_x *x;
  struct I {
    int z;
  } i;
  I *k(I);
};

extern ::N::S C::*e1;
extern const ::N::S *C::*e2;
extern struct rex_x *C::*e3;
extern C::I C::*e4;
extern C::I *(C::*e5)(C::I);
extern N::B<int> C::*e6;
extern const N::S *C::**e7, *C::*e8;

extern N::B<::N::S C::*> t1;
extern N::B<N::S (C::*)(int)> t2;
extern N::B<S C::*> t3;
extern N::B<C::I *(C::*)(C::I)> t4;
extern N::B<N::B<int>::type C::*> t5;
extern N::B<const N::S * C::*> t6;
extern N::B<struct rex_x * C::*> t7;

typedef const N::S *C::*td;
using al = struct rex_x *C::*;
const N::S *C::*ret(const N::S *C::*p, struct rex_x *C::*);

int sizes = sizeof(N::S (*)(int)) + sizeof(N::S (C::*)(int)) +
            sizeof(C::I C::*) + sizeof(C::I * (C::*)(C::I)) +
            alignof(const N::S *C::*) + sizeof(struct rex_x * C::*);

namespace O {
using N::S;
extern S C::*o1;
extern ::S C::*o2;
extern N::B<S C::*> o3;
} // namespace O
namespace Q {
using namespace N;
extern N::S C::*q1;
extern B<int> C::*q2;
} // namespace Q

int use() {
  using local = N::S C::*;
  local l = &C::h;
  (void)(N::S C::*)l;
  (void)reinterpret_cast<const N::S * C::*>(l);
  auto lambda = [](const N::S *C::*p) -> const N::S *C::* { return p; };
  const N::S *C::**made = new (const N::S *C::*)(&C::b);
  return lambda(*made) == &C::b;
}
