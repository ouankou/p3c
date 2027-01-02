// The name of a partial specialization inside of it, where it stands for the
// name with all arguments: in front of member templates, in the types of
// pointers to members and as a type
template <typename T, int N> struct rex_box;

template <int N> struct rex_box<long, N> {
  template <typename U> U scaled(U x) const { return x * N; }
  template <typename U> static U twice(U x) { return 2 * x; }
  template <typename U> static constexpr U number = U(N);
  template <typename U> struct inner {
    U x;
  };
  int members(int n) {
    return rex_box::scaled<int>(n) + rex_box::template scaled<int>(n) +
           this->rex_box::template scaled<int>(n);
  }
  int statics(int n);
};

template <int M> int rex_box<long, M>::statics(int n) {
  typename rex_box::template inner<int> value = {M};
  return rex_box::twice<int>(n) + rex_box::template twice<int>(n) +
         rex_box::number<int> + value.x;
}

template <typename T, int N> struct rex_box<T *, N> {
  typedef T rex_box::*pointer;
  T first, second;
  T rex_box::*member = &rex_box::second;
  int get(int x) const { return x + N; }
  template <typename U> U scaled(U x) const { return x * N; }
  int read(T rex_box::*which) const { return this->*which; }
  int data(int n);
  int functions(int n);
};

template <typename V, int M> int rex_box<V *, M>::data(int n) {
  V rex_box::*one = &rex_box::first;
  V rex_box<V *, M>::*other = &rex_box<V *, M>::second;
  V rex_box::*const both[] = {one, other};
  pointer chosen = n > 2 ? member : one;
  rex_box *self = this;
  rex_box copy = *self;
  return self->*one + copy.*other + this->**both + read(chosen);
}

template <typename V, int M> int rex_box<V *, M>::functions(int n) {
  int (rex_box::*one)(int) const = &rex_box::get;
  int (rex_box::*other)(int) const = &rex_box::template scaled<int>;
  return (this->*one)(n) + (this->*other)(n);
}

template <int... N> struct rex_list;
template <int N, int... Rest> struct rex_list<N, 3, Rest...> {
  template <typename U> static U more(U x) {
    return x + N + static_cast<U>(sizeof...(Rest));
  }
  static int get(int x) { return rex_list::more<int>(x); }
};

enum rex_kind { rex_first = 1, rex_second };
template <rex_kind K, bool B, int N> struct rex_state;
template <bool B, int N> struct rex_state<rex_second, B, N> {
  template <typename U> static U more(U x) { return B ? x + N : x; }
  static int get(int x) { return rex_state::more<int>(x); }
};

int main() {
  rex_box<long, 4> box;
  if (box.members(2) != 24)
    return 1;
  if (box.statics(5) != 28)
    return 2;
  rex_box<int *, 3> pointers = {1, 20};
  if (pointers.data(5) != 42)
    return 5;
  if (pointers.functions(10) != 43)
    return 6;
  if (rex_list<5, 3, 1, 1>::get(10) != 17)
    return 3;
  return rex_state<rex_second, true, 6>::get(1) == 7 ? 0 : 4;
}
