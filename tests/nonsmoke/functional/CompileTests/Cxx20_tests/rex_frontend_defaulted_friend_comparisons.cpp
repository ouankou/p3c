// Defaulted comparisons that are friends of their class.

#include <compare>

struct number {
  friend bool operator==(const number &, const number &) = default;
  friend auto operator<=>(const number &, const number &) = default;
  int value = 0;
};
template <typename T> struct box {
  T value;
  friend bool operator==(const box &, const box &) = default;
};

// The comparison of a nested class, used ahead of it.
class token {
public:
  token(int *state = nullptr) : state{state} {}
  friend bool operator==(const token &a, const token &b) {
    return a.state == b.state;
  }

private:
  struct reference {
    friend bool operator==(const reference &, const reference &) = default;
    int *value;
  };
  reference state;
};
struct holder {
  number n;
  bool same(const holder &other) const { return n == other.n; }
};

int main() {
  number a, b{1};
  box<int> c{1}, d{2};
  holder h{a}, i{b};
  token s, t(&a.value);
  if (a == b || !(a != b) || !(a <= b) || c == d || h.same(i))
    return 1;
  return s == t || !(s == token());
}
