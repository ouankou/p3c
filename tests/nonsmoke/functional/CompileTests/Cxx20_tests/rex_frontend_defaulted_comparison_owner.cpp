// Clang synthesizes the bodies of defaulted comparisons and declares the
// operator== of a defaulted operator<=>.  The synthesized `cmp` result
// variable belongs to a semantic definition, and the implicit operator==
// befriended by a defaulted friend operator<=> has no source surface.
#include <compare>

struct Member {
  int x;
  int y;
  auto operator<=>(const Member &) const = default;
};

struct Friend {
  int x;
  friend auto operator<=>(const Friend &, const Friend &) = default;
};

template <class T> struct Pair {
  T first;
  T second;
  friend auto operator<=>(const Pair &, const Pair &) = default;
};

bool compare_all(Member a, Member b, Friend c, Friend d, Pair<int> e,
                 Pair<int> f) {
  return (a <= b) && (c == d) && (c < d) && (e == f) && (e < f);
}
