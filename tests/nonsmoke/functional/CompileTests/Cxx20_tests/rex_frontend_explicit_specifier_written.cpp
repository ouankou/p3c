// An explicit-specifier belongs to the function, but only the declaration
// in the function's own class definition, or a deduction guide, writes it.
// Out-of-line definitions and friend declarations in another class do not.

template <class T> struct Box {
  explicit Box(T v) : value(v) {}
  explicit(sizeof(T) > 1) Box(T a, T b) : value(a + b) {}
  explicit operator bool() const { return value != 0; }
  template <class U> explicit Box(U *p) : value(*p) {}
  T value;
};

template <class T> Box(T, T) -> Box<T>;
template <class T> explicit Box(T *) -> Box<T>;

struct Plain {
  explicit Plain(int);
  explicit(false) Plain(long, long);
  explicit operator int() const;
  int v;
};

class Gate {
  friend Plain::Plain(int);
  friend Plain::operator int() const;
  static int bias;

public:
  static int current() { return bias; }
};

int Gate::bias = 1;

Plain::Plain(int x) : v(x + Gate::bias) {}
Plain::Plain(long a, long b) : v(static_cast<int>(a * b)) {}
Plain::operator int() const { return v - Gate::bias; }

int main() {
  Box<int> one(1);
  Box pair(2, 3);
  int k = 4;
  Box<int> pointed(&k);
  Plain plain(5);
  Plain product = {2L, 3L};
  return (static_cast<bool>(one) ? 0 : 1) + pair.value + pointed.value +
         static_cast<int>(plain) + product.v + Gate::current() - 21;
}
