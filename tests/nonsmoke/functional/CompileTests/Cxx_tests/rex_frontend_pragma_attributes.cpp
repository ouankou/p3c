// Attributes that `#pragma clang attribute` gives to the declarations between
// a push and its pop.
#define PUSH                                                                   \
  _Pragma("clang attribute hidden.push(__attribute__((visibility(\"hidden\"), abi_tag(\"x\"))), apply_to = function)")
#define POP _Pragma("clang attribute hidden.pop")

#pragma clang attribute push(__attribute__((visibility("hidden"))), apply_to = function)
int function() { return 1; }
template <typename T> T function_template(T t) { return t; }
struct record {
  int member() { return 2; }
  static int defined_later();
  __attribute__((noinline)) int with_own_attribute() { return 4; }
};
#pragma clang attribute pop
int record::defined_later() { return 3; }

PUSH
int from_macro() { return 5; }
template <typename T> struct class_template {
  T t;
  T member() const { return t; }
  template <typename U> U member_template(U u) const { return u + t; }
};
POP

#pragma clang attribute push([[gnu::noinline]], apply_to = function)
int nested();
#pragma clang attribute push(__attribute__((cold)), apply_to = function)
int nested() { return 6; }
#pragma clang attribute pop
#pragma clang attribute pop

int main() {
  record r;
  int sum = function() + function_template(1) + r.member();
  sum += record::defined_later() + r.with_own_attribute();
  sum += from_macro() + class_template<int>{1}.member();
  sum += class_template<int>{1}.member_template(1L) + nested();
  return sum - 25;
}
