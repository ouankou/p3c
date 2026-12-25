// A using declaration names an enum or a type with the keywords and the
// qualifier of its source.  <compare> has one, too.
#include <compare>

enum class color { red, green };

namespace outer {
enum class shade { dark, light };
typedef shade shade_typedef;
using shade_alias = shade;
namespace inner {
enum size { small, large };
}
} // namespace outer

using enum color;
using enum outer::shade_typedef;

namespace other {
using enum outer::shade_alias;
}

struct member {
  using enum outer::inner::size;
  int get() { return large; }
};

struct holder {
  enum class letter { a, b };
};

template <class T> struct class_template {
  using enum holder::letter;
  holder::letter value = b;
  T other;
  int get() { return value == b ? other : 0; }
};

template <class T> int function_template(T t) {
  using enum holder::letter;
  auto x = b;
  return x == b ? t : 0;
}

int in_switch(color c) {
  switch (c) {
    using enum color;
  case red:
    return 1;
  case green:
    return 2;
  }
  return 0;
}

template <class T> struct base {
  typedef T type;
  T value;
};

struct known_base : base<int> {
  using typename base<int>::type;
  type own;
};

template <class T> struct dependent_base : base<T> {
  using typename base<T>::type;
  using base<T>::value;
  type own;
};

int main() {
  using enum ::outer::inner::size;
  class_template<int> c{.other = 3};
  known_base k;
  k.own = 4;
  dependent_base<int> d;
  d.own = 5;
  d.value = 6;
  bool ok = static_cast<int>(green) == 1 && static_cast<int>(light) == 1 &&
            static_cast<int>(other::dark) == 0 && small == 0 &&
            member::large == 1 && member().get() == 1 && c.get() == 3 &&
            static_cast<int>(class_template<char>::b) == 1 &&
            function_template(7) == 7 && in_switch(color::red) == 1 &&
            k.own == 4 && d.own + d.value == 11 && (1 <=> 2) < 0;
  return ok ? 0 : 1;
}
