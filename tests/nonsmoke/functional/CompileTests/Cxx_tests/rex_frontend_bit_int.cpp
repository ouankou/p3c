// _BitInt(N) with a width that depends on a template parameter, as in the
// standard library of LLVM

namespace library {
constexpr int bits = 24;
template <class T> struct traits {
  static constexpr int width = 0;
  static constexpr bool is_signed = false;
};
template <int N> struct traits<_BitInt(N)> {
  static constexpr int width = N;
  static constexpr bool is_signed = true;
};
template <int N> struct traits<unsigned _BitInt(N)> {
  static constexpr int width = N;
  static constexpr bool is_signed = false;
};

template <class = int> int abs(int x) { return x < 0 ? -x : x; }
template <int N> _BitInt(N) abs(_BitInt(N) x) { return x < 0 ? -x : x; }
template <int N> unsigned _BitInt(N) abs(unsigned _BitInt(N) x) { return x; }

template <int N> struct number {
  _BitInt(N) value;
  using wide = _BitInt(2 * N);
  wide square() const { return wide(value) * value; }
  _BitInt(N + 1) next() const;
  template <int M> _BitInt(M) convert() const { return value; }
};
template <int N> _BitInt(N + 1) number<N>::next() const {
  return _BitInt(N + 1)(value) + 1;
}
} // namespace library

template <class T> int size_of(T) { return library::traits<T>::width; }
template <unsigned _BitInt(8) N> int constant() { return N; }
template <class T, int N = sizeof(T) * 8> _BitInt(N) to_bits(T x) { return x; }

_BitInt(library::bits) global = 1;
int overloaded(_BitInt(8)) { return 8; }
int overloaded(_BitInt(9)) { return 9; }
int overloaded(unsigned _BitInt(8)) { return 80; }

static_assert(library::traits<_BitInt(24)>::width == 24, "signed width");
static_assert(library::traits<unsigned _BitInt(9)>::width == 9, "width");
static_assert(!library::traits<unsigned _BitInt(9)>::is_signed, "unsigned");

// The type at the end of a declaration
#define BITS _BitInt
#define WIDTH(N) _BitInt(N)
#define EMPTY
using qualified = _BitInt(7) const;
using attributed = _BitInt(12) __attribute__((aligned(8)));
using renamed = BITS(7);
using expanded = WIDTH(4 + 4);
using before_macro = _BitInt(13) EMPTY;
template <int N> using scaled = _BitInt(N * (2 + 1));
auto trailing(int x) -> _BitInt(9);
auto trailing(int x) -> _BitInt(9) { return x; }
struct converter {
  auto member() const -> BITS(11);
  friend auto friendly(const converter &) -> _BitInt(12);
  template <int N> auto constant() const -> _BitInt(N);
  operator _BitInt(13)() const { return 13; }
};
auto converter::member() const -> BITS(11) { return 11; }
auto friendly(const converter &) -> _BitInt(12) { return 12; }
template <int N> auto converter::constant() const -> _BitInt(N) { return N; }

int trailing_types() {
  converter object;
  qualified a = 1;
  attributed b = 2;
  renamed c = 3;
  expanded d = 4;
  before_macro e = 5;
  scaled<4> f = 6;
  auto *pointer = new _BitInt(33)(7);
  int sum = int(a) + int(b) + int(c) + int(d) + int(e) + int(f) + int(*pointer);
  delete pointer;
  return sum - 28 + int(trailing(9)) - 9 + int(object.member()) - 11 +
         int(friendly(object)) - 12 + int(object.constant<15>()) - 15 +
         int(static_cast<_BitInt(13)>(object)) - 13 + int(sizeof(_BitInt(40))) -
         8;
}

int main() {
  _BitInt(8) small = -5;
  unsigned _BitInt(library::bits) positive = 5;
  library::number<8> number{3};
  library::number<8>::wide wide = number.square();
  auto lambda = [](_BitInt(5) x)->_BitInt(6) { return x; };
  _BitInt(33) values[] = {1, 2, 3};
  int sum = 0;
  for (_BitInt(33) value : values)
    sum += int(value);
  return int(library::abs(small)) - 5 + int(library::abs(positive)) - 5 +
         library::abs(-1) - 1 + size_of(small) - 8 + size_of(positive) - 24 +
         int(wide) - 9 + int(number.next()) - 4 + size_of(number.next()) - 9 +
         int(number.convert<40>()) - 3 + constant<200>() - 200 +
         size_of(to_bits(short(1))) - 16 + overloaded(small) - 8 +
         overloaded(_BitInt(9)(1)) - 9 + overloaded((unsigned _BitInt(8))(1)) -
         80 + int(lambda(3)) - 3 + int(global) - 1 + sum - 6 +
         trailing_types();
}
