// The instantiated variables of the first namespace need declarations that
// come later.
namespace library {
template <typename T> constexpr bool is_reference = false;
template <typename T> constexpr bool is_reference<T &> = true;
template <typename T, typename U> constexpr bool is_same = false;
template <typename T> constexpr bool is_same<T, T> = true;
} // namespace library

namespace library {
// A partial specialization that is declared ahead of its definition.
template <typename T> struct traits;
template <typename T> struct traits<T *>;
template <typename T> struct traits {
  static constexpr int value = 0;
};
template <typename T> struct traits<T *> {
  using type = T;
  static constexpr int value = 1;
};

template <typename T> struct text {
  T value;
};
namespace detail {
template <typename T> using string = text<T>;
}

template <typename T> struct view {
  template <bool Const> using base = typename traits<T>::type;
  template <bool Const> struct iterator {
    base<Const> value;
  };
  typename traits<T>::type first;
  int get(detail::string<T> s) { return traits<T>::value + *s.value; }
  iterator<true> begin() { return {first}; }
};

template <typename T> int category(T &&) { return is_reference<T &&> ? 1 : 2; }

// A class whose conversion uses a variable with this class as an argument.
template <typename... T> struct any {
  int value;
  template <typename U, bool = is_same<U, any>>
  any(U u) : value(is_same<double, any> + is_same<int, U> + u) {}
};

// Variables that are initialized with specializations of a variable template.
template <typename T> constexpr T pi_v = T(3);
constexpr double pi = pi_v<double>;
template <typename T> struct tag {};
template <typename T> constexpr tag<T> all;
constexpr auto &reference = all<int>;

// A constructor is needed by one that is defaulted.
class source;
class token {
public:
  token() = default;
  token(token &&) = default;
  int owners() const { return ref.count; }

private:
  friend class source;
  struct state {
    state() = default;
    explicit state(const source &) : count(1) {}
    state(const state &other) : count(other.count + 1) {}
    state(state &&other) noexcept : count(other.count) { other.count = 0; }
    int count = 0;
  };
  state ref;
  explicit token(const state &other) : ref{other} {}
};
class source {
public:
  source() : ref(*this) {}
  source(source &&) noexcept = default;
  token get() const { return token(ref); }

private:
  token::state ref;
};
struct task {
  source owner;
  template <typename F> explicit task(F &&f) {
    if (is_reference<F &>)
      f(owner.get());
  }
};
} // namespace library

int main() {
  int value = 2, owners = 0;
  library::view<int *> v{1};
  library::any<int, double> a = 2;
  {
    library::task t([&](library::token k) { owners += k.owners(); });
  }
  return library::category(v) + library::category(v.begin()) - 3 +
         v.get({&value}) - 3 + v.begin().value - 1 + a.value - 3 +
         (library::pi > 3) + (&library::reference != &library::all<int>) +
         owners - 2;
}
