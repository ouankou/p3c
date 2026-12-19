// A tuple-like structured binding initializes each holding variable with an
// implicit `get<i>(e)` (or `e.get<i>()`), a template-id the compiler writes.
// Its synthetic spelling is owned by the binding's scope, which the AST copy
// reaches before the holding variables.
#include <cstddef>
#include <utility>

struct value {
  int v;
};

struct free_tuple {};
struct member_tuple {
  template <std::size_t I> value get() const { return value{int(I) + 10}; }
};

namespace std {
template <> struct tuple_size<free_tuple> {
  static constexpr size_t value = 2;
};
template <size_t I> struct tuple_element<I, free_tuple> {
  using type = value;
};
template <> struct tuple_size<member_tuple> {
  static constexpr size_t value = 2;
};
template <size_t I> struct tuple_element<I, member_tuple> {
  using type = value;
};
} // namespace std

template <std::size_t I> value get(free_tuple) { return value{int(I) + 1}; }

template <typename T> constexpr int offset = 3;

int main() {
  auto [first, second] = free_tuple{};
  auto [third, fourth] = member_tuple{};
  return first.v + second.v + third.v + fourth.v + offset<int> == 27 ? 0 : 1;
}
