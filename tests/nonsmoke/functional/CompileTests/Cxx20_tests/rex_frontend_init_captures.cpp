// An init-capture is written with `=`, parentheses or braces.  With `= {...}`,
// it is a std::initializer_list, so the output has to keep the form.
#include <initializer_list>

struct explicit_copy {
  int value;
  explicit explicit_copy(int value) : value(value) {}
  explicit explicit_copy(const explicit_copy &other) : value(other.value) {}
};
struct converted {
  int value;
  converted(int value) : value(value) {}
  operator int() const { return value; }
};
struct pair {
  int first, second;
};

int forms(int number) {
  pair object = {3, 4};
  auto assigned = [x = number] { return x; };
  auto direct = [x(number)] { return x; };
  auto braced = [x{number}] { return x; };
  auto list = [x = {number, number}] { return static_cast<int>(x.size()); };
  auto direct_reference = [&x(number)] { return ++x; };
  auto parentheses = [x((number))] { return x; };
  auto braced_object = [x{object}] { return x.first; };
  auto direct_object = [x(pair{5, 6})] { return x.second; };
  return assigned() + 10 * direct() + 100 * braced() + 1000 * list() +
         direct_reference() + parentheses() +
         braced_object() + direct_object();
}

int objects(const converted &object) {
  auto direct = [x(object)] { return x.value; };
  auto braced = [x{converted(2)}] { return x.value; };
  auto copied = [x(explicit_copy(3))] { return x.value; };
  auto named = [x = converted{4}] { return x.value; };
  return direct() + 10 * braced() + 100 * copied() + 1000 * named();
}

int casts(int number, double fraction) {
  auto functional = [x = int(fraction)] { return x; };
  auto c_style = [x = (int)fraction] { return x; };
  auto named = [x = static_cast<int>(fraction)] { return x; };
  auto reference = [&x = const_cast<int &>(number)] { return x++; };
  auto conversion = [x = int(converted(7))] { return x; };
  auto empty = [x = int()] { return x; };
  auto sum = [x = int(fraction) + int{1}] { return x; };
  reference();
  return functional() + 10 * c_style() + 100 * named() + 1000 * number +
         conversion() + empty() + sum();
}

int nested(int number) {
  auto outer = [inner = [number](int value) { return number + value; },
                &same = number](int value) {
    ++same;
    return inner(value) + same;
  };
  auto generic = [x = [y{number}] { return y; }()](auto value) {
    return x + value;
  };
  return outer(1) + 100 * generic(2);
}

template <typename First, typename... Rest>
int dependent(First first, Rest... rest) {
  auto direct = [x(first)] { return x; };
  auto braced = [x{first}] { return x; };
  auto packs = [... x = rest] { return (x + ... + 0); };
  auto direct_packs = [... x(rest)] { return (x + ... + 0); };
  auto braced_packs = [... x{rest}] { return (x + ... + 0); };
  auto references = [&... x = rest] { return (++x + ... + 0); };
  auto both = [first, ... x = rest + 1](auto... value) {
    return first + (x + ... + 0) + (value + ... + 0);
  };
  return direct() + 10 * braced() + 100 * packs() + 1000 * direct_packs() +
         10000 * braced_packs() + references() + both(1, 2);
}

struct member {
  int value;
  // The capture names a type that the class declares later.
  int call() {
    auto function = [x = number(value), self = *this] { return x + self.value; };
    return function();
  }
  using number = int;
};

int main() {
  if (forms(1) != 2123)
    return 1;
  if (objects(converted(1)) != 4321)
    return 2;
  if (casts(5, 2.5) != 6232)
    return 3;
  if (nested(3) != 508)
    return 4;
  if (dependent(1, 2, 3) != 55529)
    return 5;
  return member{4}.call() == 8 ? 0 : 6;
}
