// A friend that names a specialization of a function template, which the
// program also instantiates.

template <typename T> struct cell {
  T value;
};
template <typename T> int next(T value) { return value + 1; }
template <typename T> int *place(cell<T> &c) noexcept { return &c.value; }
template <typename T> int add(T value) { return value + 2; }

struct later;
template <typename T> int read(T &object) { return object.get(); }

#define BEFRIEND friend

class user {
  int friend next<int>(int); // the first specialization
  /* and the second */ friend auto next<long>(long) -> int;
  BEFRIEND int *place<int>(cell<int> &) noexcept;
  __attribute__((unused)) friend int add<int>(int);
  friend int read<later>(later &);
  friend struct later;
  friend struct later; // once more

  int secret = 1;
};

struct later {
  int get() { return user().secret; }
};

int main() {
  cell<int> c = {5};
  later object;
  if (next(1) != 2 || next(1L) != 2 || *place(c) != 5)
    return 1;
  return add(1) == 3 && read(object) == 1 ? 0 : 2;
}
