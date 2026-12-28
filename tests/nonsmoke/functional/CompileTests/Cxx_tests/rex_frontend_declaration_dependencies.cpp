// Declarations whose types or specifiers need other declarations.  After a
// round trip through AST JSON, each one must be built behind these.

// A member with a dependent member alias template as its type.
template <typename T> struct traits {
  using type = T;
};
template <typename T> struct view {
  template <bool C> using base = typename traits<T>::type;
  template <bool C> struct iterator {
    base<C> value;
  };
  typename traits<T>::type first;
};

// The types of these functions are equal, and use parameter packs.
template <typename... T> struct pack {
  template <typename... U> static constexpr bool is_empty() {
    return sizeof...(U) == 0;
  }
  int first(const T &...) noexcept(is_empty<const T &...>()) { return 1; }
  int second(const T &...) noexcept(is_empty<const T &...>()) { return 2; }
};

// Return types that use parameters, with and without an earlier declaration.
template <typename T> auto next(T t) -> decltype(t + 1) { return t + 1; }
template <typename T> auto twice(T value) -> decltype(value * 2);
template <typename T> auto twice(T t) -> decltype(t * 2) { return t * 2; }
template <typename T> struct arithmetic {
  auto add(T t, T u) -> decltype(t + u) { return t + u; }
  auto subtract(T t, T u) -> decltype(t - u);
};
template <typename T>
auto arithmetic<T>::subtract(T u, T t) -> decltype(u - t) {
  return u - t;
}

// Return types and exception specifications that use members.
struct counter {
  int count;
  auto get() const -> decltype(count) { return count; }
  auto following() const -> decltype(this->count + 1) { return count + 1; }
  void clear() noexcept(noexcept(count = 0)) { count = 0; }
};

// An exception specification that calls `operator new`.
int allocates(int x) noexcept(noexcept(new int(x))) { return x; }

// A friend declaration names the specialization first.
template <typename T> struct special;
template <template <typename> class P> class opened {
  int value;
  friend struct special<char>;
  friend struct P<char>;

public:
  explicit opened(int v) : value(v) {}
};
template <> struct special<char> {
  template <typename T> static int read(const T &from) { return from.value; }
};
template <typename T> class owner {
  int value = 4;
  friend T;
};
struct reader {
  static int read(const owner<reader> &from) { return from.value; }
};

// The type of the function is an enum of its body.
template <typename T> auto last(T) {
  enum kind { a = 1, b };
  return b;
}

// Declarators that declare classes.
int (*callback)(struct callback_argument *);
struct callback_argument {
  int a;
} argument = {5};
int read_argument(callback_argument *p) { return p->a; }
template <typename T> int (*callbacks)(struct template_argument *, T) = nullptr;
struct template_argument {
  int a;
};

int complex_parts() {
  double _Complex z = 3.0;
  __real__ z = 4.0;
  __imag__ z = 5.0;
  double _Complex conjugate = ~z;
  return __real__ z + __imag__ conjugate;
}

// A variable whose symbol has another name
int named __asm__("rex_declaration_dependency") = 10;
extern "C" int named_again __asm__("rex_declaration_dependency")
    __attribute__((unused));

int main() {
  view<int>::iterator<true> iterator{1};
  if (iterator.value != 1 || view<int>{2}.first != 2)
    return 1;
  if (pack<int>().first(0) + pack<>().second() != 3 ||
      noexcept(pack<int>().first(0)) || !noexcept(pack<>().second()))
    return 2;
  if (next(1) != 2 || twice(2) != 4 || arithmetic<int>().add(1, 2) != 3 ||
      arithmetic<int>().subtract(1, 2) != -1)
    return 3;
  counter c{1};
  if (c.get() != 1 || c.following() != 2 || !noexcept(c.clear()))
    return 4;
  if (allocates(0) != 0 || noexcept(allocates(0)))
    return 5;
  if (special<char>::read(opened<special>(6)) != 6 ||
      reader::read(owner<reader>()) != 4)
    return 6;
  if (last(0) != 2)
    return 7;
  callback = read_argument;
  if (callback(&argument) != 5 || callbacks<int> != nullptr)
    return 8;
  if (complex_parts() != -1)
    return 9;
  if (named_again != 10)
    return 10;
  return 0;
}
