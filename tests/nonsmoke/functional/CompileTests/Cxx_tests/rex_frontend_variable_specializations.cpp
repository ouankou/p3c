// Implicit specializations of variable templates that name declarations of a
// later part of the namespace

namespace library {
template <class F> constexpr int size = sizeof(F);
template <class T> constexpr int members = T::count;
template <class T> constexpr int members<T *> = members<T> + 1;
template <class T> constexpr T made = T(3);
template <class F> bool called = F()() == 2;
} // namespace library

namespace library {
inline void fail(int code);

class error {
  int code;
  error(int c, int) : code(c) {}
  friend void fail(int);

public:
  int get() const { return code; }
};

// Declared above of the class
void fail(int code) { throw error(code, 0); }

struct base {
  int state;
  base() : state(0) {}
  virtual ~base() {}
  void attach() {
    if (state)
      fail(state);
    state = 1;
  }
};

template <class T> struct shared : base {
  static const int count = 2;
  T value;
  void set(T v) {
    if (state > 1)
      fail(3);
    value = v;
  }
};

template <class T> struct future {
  shared<T> *state;
  explicit future(shared<T> *s) : state(s) { state->attach(); }
  T get();
};
template <class T> T future<T>::get() { return state->value; }

template <class T> int pointer_size(T) {
  return size<void (shared<T>::*)(T)> + members<shared<T>> +
         members<future<T> *> + size<future<T>>;
}
template <class T> struct shared<T *> : shared<T> {};
template <> struct shared<long> {
  static const int count = 5;
};

struct amount {
  int n;
  explicit constexpr amount(int v) : n(v) {}
  int twice() const { return 2 * n; }
};
struct functor {
  int operator()() const { return amount(1).twice(); }
};
} // namespace library

template <> struct library::future<char> {
  static const int count = 7;
  char data[4];
};

int main() {
  using namespace library;
  shared<int> s;
  s.set(5);
  future<int> f(&s);
  int result = f.get() - 5;
  try {
    s.attach();
  } catch (const error &e) {
    result += e.get() - 1;
  }
  result += pointer_size('a') - int(sizeof(void (base::*)())) - 2 - 8 - 4;
  result += members<shared<long>> - 5 + members<shared<int *>> - 2;
  result += made<amount>.twice() - 6 + !called<functor>;
  result += int(sizeof(made<amount>)) - int(sizeof(int));
  return result;
}
