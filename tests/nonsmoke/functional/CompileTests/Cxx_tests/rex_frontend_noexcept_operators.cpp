// Calls of overloaded operators and conversions in the exception specification
// of a function.

#include <new>

typedef int vector __attribute__((vector_size(16)));

struct value {
  bool operator==(value) const noexcept { return true; }
  int operator()(int x) const noexcept { return x; }
  int operator[](int x) const noexcept { return x; }
  operator int() const noexcept { return 0; }
  template <class T> int operator+(T) const noexcept { return 1; }
  value operator++() { return *this; }
};
bool operator!=(value, value) noexcept { return false; }
template <class T> T operator-(value, T x) noexcept { return x; }

value first, second;
value *pointer = &first;
vector numbers;

int member(int x) noexcept(noexcept(first == second)) { return x; }
int call(int x) noexcept(noexcept(first(1))) { return x; }
int indirect(int x) noexcept(noexcept((*pointer)(1))) { return x; }
int named(int x) noexcept(noexcept(pointer->operator()(1))) { return x; }
int subscript(int x) noexcept(noexcept(first[1])) { return x; }
int function(int x) noexcept(noexcept(first != second)) { return x; }
int member_template(int x) noexcept(noexcept(first + 1)) { return x; }
int function_template(int x) noexcept(noexcept(first - 1)) { return x; }
int conversion(int x) noexcept(noexcept(x + first)) { return x; }
int named_conversion(int x) noexcept(noexcept(first.operator int())) {
  return x;
}
int cast(int x) noexcept(noexcept(static_cast<int>(first))) { return x; }
int temporary(int x) noexcept(noexcept(value{} == value())) { return x; }
int increment(int x) noexcept(noexcept(++first)) { return x; }
int allocation(int x) noexcept(noexcept(new value)) { return x; }
int placement(int x) noexcept(noexcept(new (std::nothrow) value())) {
  return x;
}
int shuffle(int x) noexcept(noexcept(__builtin_shufflevector(numbers, numbers,
                                                             0, 1, 2, 3))) {
  return x;
}

static_assert(noexcept(member(0)) && noexcept(call(0)) &&
                  noexcept(indirect(0)) && noexcept(named(0)) &&
                  noexcept(subscript(0)) && noexcept(function(0)) &&
                  noexcept(member_template(0)) &&
                  noexcept(function_template(0)) && noexcept(conversion(0)) &&
                  noexcept(named_conversion(0)) && noexcept(cast(0)) &&
                  noexcept(temporary(0)) && noexcept(placement(0)) &&
                  noexcept(shuffle(0)),
              "the operand of each specification is noexcept");
static_assert(!noexcept(increment(0)) && !noexcept(allocation(0)),
              "the operand of each specification can throw");

int main() {
  return member(0) + call(0) + indirect(0) + named(0) + subscript(0) +
         function(0) + member_template(0) + function_template(0) +
         conversion(0) + named_conversion(0) + cast(0) + temporary(0) +
         increment(0) + allocation(0) + placement(0) + shuffle(0);
}
