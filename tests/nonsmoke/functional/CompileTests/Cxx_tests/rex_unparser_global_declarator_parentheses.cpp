// A type name followed by `::` continues as a nested-name-specifier:
// `INT ::f(int)` reads as `INT::f(int)`.  A globally qualified declarator-id
// after such specifiers keeps its parentheses, as in `INT (::f)(int)`.  After
// a keyword type, a pointer or a reference, or with no type, it needs none.

typedef int INT;

int f(int);

template <class T> struct Box {
  T value;
};

struct S {
  int x;
};

enum class Color { red = 7 };

namespace N {
INT g(int);
template <class T> INT h(T);
struct S make();
Color pick();
template <class T> T twice(T);
} // namespace N

struct C {
  static const INT constant;
  static INT array[2];
  static INT *pointer;
  static Box<int> box;
  static Box<int> make_box();
  template <class T> static T identity(T);
  static decltype(1) declared;
  C();
  ~C();
  int get() const;
};

struct A {
  friend int ::f(int);
  friend INT(::f)(int);
  friend INT(::N::g)(int);
};

int f(int x) { return x + 1; }
INT(::N::g)(int x) { return x * 2; }
template <> INT(::N::h<int>)(int x) { return x + 3; }
struct S(::N::make)() { return S{5}; }
Color(::N::pick)() { return Color::red; }
template <class T> T(::N::twice)(T t) { return t + t; }

const INT(::C::constant) = 6;
INT(::C::array)[2] = {7, 8};
INT * ::C::pointer = 0;
Box<int>(::C::box) = {9};
Box<int>(::C::make_box)() { return Box<int>{10}; }
template <class T> T(::C::identity)(T t) { return t; }
decltype(1)(::C::declared) = 11;
::C::C() {}
::C::~C() {}
int ::C::get() const { return constant; }

int main() {
  C c;
  return f(0) + N::g(1) + N::h(1) + N::make().x + static_cast<int>(N::pick()) +
         N::twice(2) + C::constant + C::array[1] + (C::pointer == 0) +
         C::box.value + C::make_box().value + C::identity(1) + C::declared +
         c.get() - 75;
}
