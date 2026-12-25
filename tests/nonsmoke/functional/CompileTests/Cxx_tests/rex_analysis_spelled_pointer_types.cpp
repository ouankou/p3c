// The alias analysis follows a pointer or reference however its type is
// written.
struct base {
  int a;
  virtual int value() { return 1; }
  virtual ~base() {}
} object;
struct derived : base {
  int value() { return 2; }
} other;

base *global = &object;
decltype(global) by_decltype = &other;
__typeof__(global) by_typeof = &other;

struct names {
  typedef base *pointer;
};
template <class T> struct names_of {
  typedef T *pointer;
  using reference = T &;
  using type = T;
};
template <class T> using pointer_to = T *;

// Members that a constructor initializes with zero.
template <class T> struct zero {
  typedef names::pointer pointer;
  pointer first;
  names::pointer second;
  zero() : first(), second() {}
};

int by_name() {
  names::pointer first = &object;
  names_of<base>::pointer second = &other;
  names_of<base>::reference third = *second;
  names_of<base *>::type fourth = &third;
  pointer_to<base> fifth = fourth;
  return first->value() + second->value() + third.value() + fourth->value() +
         fifth->value() + first->a;
}

int main() {
  decltype((global)) reference = global;
  reference = by_decltype;
  decltype(reference->a) value = reference->value();
  __typeof__(*global) *pointer = by_typeof;
  return value + pointer->value() - 4 + reference->a + by_name() - 9 +
         (zero<int>().first != zero<int>().second);
}
