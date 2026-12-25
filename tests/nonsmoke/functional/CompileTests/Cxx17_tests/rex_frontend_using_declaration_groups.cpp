// One using-declaration can name several declarations.
namespace Names {
int one = 1, two = 2;
int function() { return 3; }
struct Type {
  int value = 4;
};
} // namespace Names
using Names::function, ::Names::Type;
using Names::one, Names::two;

namespace Nested {
using Names::one, Names::two;
}

struct Base {
  int member = 5;
  int method() { return 6; }
  int method(int a) { return a; }
  enum Enumeration { enumerator = 7 };
};
class Derived : private Base {
public:
  using Base::Enumeration, Base::enumerator;
  using Base::member, Base::method;
};

template <class T> struct DependentBase {
  typedef T Value;
  int member;
  DependentBase(int a) : member(a) {}
  int method() { return member + 1; }
};
template <class T> struct Dependent : DependentBase<T> {
  using DependentBase<T>::member, DependentBase<T>::method;
  using DependentBase<T>::DependentBase, typename DependentBase<T>::Value;
  Value sum() { return member + method(); }
};

// Each name can be a pack, which can be empty.
template <class... Ts> struct Overloaded : Ts... {
  using Ts::operator()...;
};
template <class... Ts> struct Constructed : Ts... {
  using Ts::operator()..., Ts::Ts...;
};
struct FromInt {
  int start = 0;
  FromInt() = default;
  FromInt(int a) : start(a) {}
  int operator()(int a) { return start + a; }
};
struct FromPointer {
  int operator()(const char *) { return 8; }
};

int main() {
  using Nested::one, Nested::two;
  if (one + two + function() + Type().value != 10)
    return 1;
  Derived derived;
  if (derived.member + derived.method() + derived.method(1) !=
      5 + Derived::enumerator)
    return 2;
  Dependent<int> dependent(9);
  if (dependent.sum() != 19)
    return 3;
  Overloaded<FromInt, FromPointer> overloaded;
  Overloaded<> none;
  Constructed<FromInt> constructed(2);
  (void)none;
  return overloaded(1) + overloaded("") + constructed(1) != 12;
}
