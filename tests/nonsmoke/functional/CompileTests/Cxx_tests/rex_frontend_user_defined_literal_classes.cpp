// User-defined literals whose class has calls in its member declarations.

constexpr long gcd(long m, long n) { return n == 0 ? m : gcd(n, m % n); }
template <long N, long D> struct ratio {
  static constexpr long num = N;
  static constexpr long den = D;
};
template <typename T, typename P> struct duration {
  T count;
  template <typename Q, long G = gcd(P::num, Q::num)>
  using common = ratio<P::num / G, Q::num / G>;
  template <typename Q>
  constexpr duration(Q q, long = gcd(sizeof(Q), 2)) : count(q) {}
};
using minutes = duration<long, ratio<60, 1>>;
constexpr minutes operator""_min(unsigned long long n) { return minutes(n); }
constexpr long operator+(minutes a, minutes b) { return a.count + b.count; }

int main() {
  auto sum = 3_min + 5_min;
  using divided = minutes::common<ratio<45, 1>>;
  return sum == 8 && divided::num == 4 && divided::den == 3 ? 0 : 1;
}
