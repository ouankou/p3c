// Exception specifications: the implicit ones of defaulted members, and those
// that depend on a template parameter. Functional casts of functional casts.
struct part {
  part();
  part(const part &) noexcept(false);
  part &operator=(const part &) noexcept(false);
  ~part() noexcept(false);
  int i = 3;
};
part::part() {}
part::part(const part &p) noexcept(false) : i(p.i) {}
part &part::operator=(const part &p) noexcept(false) {
  i = p.i;
  return *this;
}
part::~part() noexcept(false) {}
struct whole {
  part a;
  whole() = default;
  whole(const whole &) = default;
  whole &operator=(const whole &) = default;
  ~whole() = default;
};
struct quiet {
  int i = 1;
  quiet() = default;
  quiet(const quiet &) = default;
  ~quiet() = default;
};
struct later {
  part a;
  later();
  later(const later &);
};
later::later() = default;
later::later(const later &) = default;

template <typename> struct weak {
  static const int kind = 0;
};
template <typename R, typename... A, bool N>
struct weak<R(A...) noexcept(N)> {
  static const int kind = N ? 1 : 2;
};
template <typename R, typename... A, bool M>
struct weak<R(A..., ...) noexcept(M)> {
  static const int kind = M ? 3 : 4;
};
template <typename R, bool N> int one(R (*f)() noexcept(N)) { return f() + N; }
template <typename S, typename T, bool M>
int two(S (*f)(T) noexcept(M), T t) {
  return f(t) + M;
}
template <typename S, typename T, bool Quiet>
int three(S (*f)(T) noexcept(Quiet), S g(T) noexcept(Quiet));
template <typename S, typename T, bool Quiet>
int three(S (*f)(T) noexcept(Quiet), S g(T) noexcept(Quiet)) {
  return f(3) + g(4);
}
template <typename C, typename R, bool B>
int member(C c, R (C::*m)() noexcept(B)) {
  return (c.*m)() + B;
}
template <typename R, typename... A, bool N>
void launder(R (*)(A...) noexcept(N)) = delete;
template <typename R, typename... A, bool N>
void launder(R (*)(A..., ...) noexcept(N)) = delete;
struct has {
  int get() noexcept { return 5; }
};
inline int none() noexcept { return 1; }
inline int same(int i) { return i; }

struct from {
  int v;
  explicit from(int v) : v(v) {}
  from(const from &p) : v(p.v + 100) {}
};
struct to {
  int v;
  to(from p, int i = 0) : v(p.v + i) {}
};
enum class color { red, green, blue };
template <typename T, int N> struct array {
  T v[N];
};
template <typename T> int casts(T t) {
  int s = from(int(t)).v;
  s += from(from(t)).v;
  s += to(from(int(t))).v + to(from(t), int(t)).v;
  s += int(long(t)) + int(int(t)) + int((long(t)));
  s += int(color(int(t)));
  s += from(int(t) + int(t)).v;
  s += from{int(t)}.v;
  s += T(int(t)) + T(T(t));
  s += sizeof(from(int(t) + 0));
  array<int, sizeof(from(int(t) + 0))> a = {{int(char(t))}};
  auto g = [](auto u) { return from(int(u)).v; };
  return s + a.v[0] + g(t);
}

int main() {
  whole w, v(w);
  v = w;
  later l, m(l);
  static_assert(!noexcept(whole(w)) && noexcept(quiet(quiet())));
  if (v.a.i != 3 || quiet().i != 1 || m.a.i != 3)
    return 1;
  if (one(none) != 2 || two(same, 2) != 2 || three(same, same) != 7 ||
      member(has(), &has::get) != 6)
    return 2;
  if (weak<int() noexcept>::kind != 1 || weak<int(int, ...)>::kind != 4 ||
      weak<int(int)>::kind != 2 || weak<int>::kind != 0)
    return 3;
  return casts(3L) == casts(3) && casts(2L) == 36 ? 0 : 4;
}
