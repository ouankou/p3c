// Members of partial specializations that are defined outside of the class and
// give the parameters of the specialization other names
template <typename A, typename B> struct rex_pair {};
template <int N> struct rex_number {};
template <typename A, typename B> struct rex_couple {
  A call;
  B value;
};

template <typename T, int N> struct rex_box;

template <typename T, int N> struct rex_box<T *, N> {
  T values[N];
  T first;
  template <typename U> U scaled(U x) const { return x * N; }
  template <typename U> using same = rex_box<U *, N>;
  T sum(int n);
  T nested(int n);
  T called(int n);
  T aliases(int n);
};

template <typename V, int M> V rex_box<V *, M>::sum(int n) {
  V result = 0;
#pragma rose_outline
  {
    for (int i = 0; i < M; i++)
      result += values[i];
    result += first + scaled<V>(n);
  }
  return result;
}

template <typename V, int M> V rex_box<V *, M>::nested(int n) {
  V result = 0;
  auto add = [&](int value) {
#pragma rose_outline
    {
      for (V &element : values)
        result += element * value;
      result += this->template scaled<int>(M);
    }
  };
  add(n);
  return result;
}

// Only the source can name the type of a lambda.
template <typename V, int M> V rex_box<V *, M>::called(int n) {
  V result = 0;
#pragma rose_outline
  {
    auto add = [](V value) { return value + M; };
    rex_couple<decltype(add), V> couple = {add, first};
    result = n * couple.call(couple.value);
  }
  return result;
}

template <typename V> using rex_triple = rex_box<V *, 3>;

template <typename V, int M> V rex_box<V *, M>::aliases(int n) {
  V result = 0;
  auto add = [&] {
#pragma rose_outline
    {
      rex_triple<V> other = {{1, 2, 3}, 4};
      result = other.template scaled<V>(n);
      result += this->template same<V>::template scaled<V>(n);
    }
  };
  add();
  return result;
}

// The names of the parameters are swapped.
template <typename T, typename S> struct rex_box<rex_pair<T, S>, 2> {
  T small;
  S large;
  template <typename U> U scaled(U x) const { return x + sizeof(T); }
  int sizes(int n);
};

template <typename S, typename T> int rex_box<rex_pair<S, T>, 2>::sizes(int n) {
  int result = 0;
#pragma rose_outline
  {
    S copy = small;
    result = sizeof(small) == sizeof(S) && sizeof(large) == sizeof(T);
    result += copy + scaled<int>(n);
  }
  return result;
}

template <int N> struct rex_box<rex_number<N>, N> {
  int value;
  int more(int n);
};

template <int M> int rex_box<rex_number<M>, M>::more(int n) {
  int result = 0;
#pragma rose_outline
  {
    rex_box<rex_number<M>, M> *self = this;
    result = self->value + M * n;
  }
  return result;
}

int main() {
  rex_box<int *, 3> box = {{1, 2, 3}, 4};
  if (box.sum(10) != 6 + 4 + 30)
    return 1;
  if (box.nested(2) != 12 + 9)
    return 2;
  if (box.called(10) != 70)
    return 5;
  if (box.aliases(10) != 30 + 30)
    return 6;
  rex_box<rex_pair<char, double>, 2> pair = {5, 6};
  if (pair.sizes(10) != 1 + 5 + 11)
    return 3;
  rex_box<rex_number<4>, 4> number = {8};
  return number.more(2) == 16 ? 0 : 4;
}
