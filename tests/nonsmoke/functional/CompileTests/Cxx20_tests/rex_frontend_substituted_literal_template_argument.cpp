// Clang builds the value of a substituted non-type template argument as a new
// literal at the parameter's use.  Character and floating literals built that
// way have no token of their own, as libstdc++ 16's <regex> exercises.
enum class E : char { a = 'a', b = 'b' };
template <char C> struct K {
  static constexpr char v = C;
};
template <unsigned char C> struct U {
  static constexpr unsigned char v = C;
};
template <wchar_t C> struct W {
  static constexpr wchar_t v = C;
};
template <char16_t C> struct C16 {
  static constexpr char16_t v = C;
};
template <E e> struct En {
  static constexpr E v = e;
};
template <typename T, T x> struct I {
  static constexpr T v = x;
};
template <double D> struct F {
  static constexpr double v = D;
};

int main() {
  return K<'x'>::v + U<'y'>::v + W<L'z'>::v + C16<u'w'>::v + (int)En<E::b>::v +
                     I<char, 'q'>::v + (int)F<1.5>::v ==
                 'x' + 'y' + 'z' + 'w' + 'b' + 'q' + 1
             ? 0
             : 1;
}
