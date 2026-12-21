// A tuple-like structured binding in a statement that is an unbraced body.
// The analysis wraps each such body in a block, which moves the binding's
// holding variables along with the decomposition.

#include <cstddef>
#include <utility>

struct rex_point {
  int x;
  int y;
  template <std::size_t I> int &get() {
    if constexpr (I == 0)
      return x;
    else
      return y;
  }
};

namespace std {
template <> struct tuple_size<rex_point> : integral_constant<size_t, 2> {};
template <size_t I> struct tuple_element<I, rex_point> {
  using type = int;
};
} // namespace std

int rex_if(std::pair<int &, int &> q) {
  if (q.first == 1)
    if (q.second == 1) {
      auto &&[a, v] = q;
      const int &k = a;
      return k + v;
    }
  return 0;
}

int rex_loop(rex_point &p) {
  int sum = 0;
  while (sum < 4)
    for (int i = 0; i < 2; ++i) {
      auto &[x, y] = p;
      sum += x + y;
    }
  return sum;
}

int main() {
  int x = 1, y = 1;
  rex_point p{1, 1};
  return rex_if({x, y}) == 2 && rex_loop(p) == 4 ? 0 : 1;
}
