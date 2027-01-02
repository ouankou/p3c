// Pointers to members of the class template around a region.  The name of the
// class without its arguments, as in `T rex_box::*`, is known only inside of
// the class.
template <typename P> struct rex_plain {
  P part;
};

template <typename T, int N> struct rex_box {
  T first, second;
  rex_box *next;
  struct inner {
    T x;
  };
  int get(int x) const { return x + first + N; }
  template <typename U> U scaled(U x) const { return x * second; }
  int inside(int n);
  int outside(int n);
  int passed(T rex_box::*value, T rex_box<T, N>::*other);
};

template <typename T, int N> int rex_box<T, N>::inside(int n) {
  int result = 0;
#pragma rose_outline
  {
    T rex_box::*value = &rex_box::second;
    T rex_box<T, N>::*other = &rex_box<T, N>::first;
    rex_box *rex_box::*link = &rex_box::next;
    T inner::*part = &inner::x;
    int (rex_box::*function)(int) const = &rex_box::get;
    int (rex_box::*instance)(int) const = &rex_box::template scaled<int>;
    inner object = {T(n)};
    result = this->*value + 2 * this->*link->*other + object.*part;
    result += (this->*function)(n) + (this->*instance)(n);
  }
  return result;
}

template <typename T, int N> int rex_box<T, N>::outside(int n) {
  int result = 0;
  T rex_box::*value = &rex_box::second;
  T rex_box::*const other = &rex_box<T, N>::first;
  T rex_box::*values[2] = {value, other};
  T rex_box::**second = &values[1];
  int (rex_box::*function)(int) const = &rex_box::get;
  rex_plain<T rex_box::*> plain = {value};
#pragma rose_outline
  {
    result = this->*value + 2 * this->*other + this->*values[0];
    result += this->**second + (this->*function)(n) + this->*plain.part;
  }
  return result;
}

template <typename T, int N>
int rex_box<T, N>::passed(T rex_box::*value, T rex_box<T, N>::*other) {
  int result = 0;
#pragma rose_outline
  {
    result = this->*value + 2 * this->*other;
  }
  return result;
}

namespace rex_space {
template <typename T, int N> struct rex_box;

// Here the name without arguments is the one of the partial specialization.
template <typename T, int N> struct rex_box<T *, N> {
  T first, second;
  int get(int x) const { return x + first + N; }
  int inside(int n);
  int outside(int n);
  int passed(T rex_box::*value, T rex_box<T *, N>::*const other);
};

template <typename V, int M> int rex_box<V *, M>::inside(int n) {
  int result = 0;
  auto add = [&] {
#pragma rose_outline
    {
      V rex_box::*value = &rex_box::second;
      V rex_box<V *, M>::*other = &rex_box<V *, M>::first;
      int (rex_box::*function)(int) const = &rex_box::get;
      result = this->*value + 2 * this->*other + (this->*function)(n);
    }
  };
  add();
  return result;
}

template <typename V, int M> int rex_box<V *, M>::outside(int n) {
  int result = 0;
  V rex_box::*value = &rex_box::second;
  V rex_box<V *, M>::*other = &rex_box<V *, M>::first;
  V rex_box::**which = &other;
  int (rex_box::*function)(int) const = &rex_box::get;
#pragma rose_outline
  {
    result = this->*value + 2 * this->**which + (this->*function)(n);
  }
  return result;
}

template <typename V, int M>
int rex_box<V *, M>::passed(V rex_box::*value,
                            V rex_box<V *, M>::*const other) {
  int result = 0;
#pragma rose_outline
  {
    result = this->*value + 2 * this->*other;
  }
  return result;
}
} // namespace rex_space

int main() {
  rex_box<int, 3> last = {20, 30, nullptr};
  rex_box<int, 3> box = {5, 7, &last};
  if (box.inside(10) != 7 + 40 + 10 + 18 + 70)
    return 1;
  if (box.outside(10) != 7 + 10 + 7 + 5 + 18 + 7)
    return 2;
  if (box.passed(&rex_box<int, 3>::second, &rex_box<int, 3>::first) != 17)
    return 5;
  rex_space::rex_box<long *, 4> special = {5, 7};
  if (special.inside(10) != 7 + 10 + 19)
    return 3;
  if (special.passed(&rex_space::rex_box<long *, 4>::second,
                     &rex_space::rex_box<long *, 4>::first) != 17)
    return 6;
  return special.outside(10) == 7 + 10 + 19 ? 0 : 4;
}
