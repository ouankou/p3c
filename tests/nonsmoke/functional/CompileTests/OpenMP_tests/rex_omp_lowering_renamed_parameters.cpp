// Members of partial specializations whose definitions give the parameters of
// the specialization other names
template <int N> struct rex_number {};
template <class T, class S> struct rex_pair {};
template <class T, class S> struct rex_couple {
  T call;
  S value;
};

template <class T, int N> struct rex_host {};

template <class T, int N> struct rex_host<T *, N> {
  T x;
  T values[N];
  T method();
  T tasks(int n);
  T called(int n);
  T aliases(int n);
  template <class U> U scaled(U n) const { return n * N; }
  template <class U> using same = rex_host<U *, N>;
};

template <class U, int M> U rex_host<U *, M>::method() {
  U result = 0;
#pragma omp parallel for num_threads(4) reduction(+ : result)
  for (int i = 0; i < M; i++)
    result += values[i] + x;
  return result;
}

template <class U, int M> U rex_host<U *, M>::tasks(int n) {
  U first = 0;
  U second = 0;
#pragma omp parallel num_threads(4)
#pragma omp single
  {
#pragma omp task shared(first)
    for (U &value : values)
      first += value * n;
#pragma omp task shared(second)
    second = this->template scaled<U>(n) + M;
  }
  return first + second;
}

// Only the source can name the type of a lambda.
template <class U, int M> U rex_host<U *, M>::called(int n) {
  U result = 0;
#pragma omp parallel num_threads(4) reduction(max : result)
  {
    auto add = [](U value) { return value + M; };
    rex_couple<decltype(add), U> couple = {add, x};
    result = n * couple.call(couple.value);
  }
  return result;
}

template <class U> using rex_triple = rex_host<U *, 3>;

template <class U, int M> U rex_host<U *, M>::aliases(int n) {
  U result = 0;
  auto add = [&] {
#pragma omp parallel num_threads(4) reduction(max : result)
    {
      rex_triple<U> other = {4, {1, 2, 3}};
      result = other.template scaled<U>(n) +
               this->template same<U>::template scaled<U>(n);
    }
  };
  add();
  return result;
}

// The names of the parameters are swapped.
template <class T, class S> struct rex_host<rex_pair<T, S>, 2> {
  T small;
  S large;
  int sizes();
};

template <class S, class T> int rex_host<rex_pair<S, T>, 2>::sizes() {
  int result = 0;
#pragma omp parallel num_threads(4) reduction(max : result)
  {
    S copy = small;
    result = copy + 10 * (sizeof(S) == sizeof(small)) +
             100 * (sizeof(T) == sizeof(large));
  }
  return result;
}

template <int N> struct rex_host<rex_number<N>, N> {
  int value;
  int more(int n);
};

template <int M> int rex_host<rex_number<M>, M>::more(int n) {
  int result = 0;
  auto add = [&]() {
#pragma omp parallel num_threads(4) reduction(max : result)
    {
      rex_host<rex_number<M>, M> *self = this;
      result = self->value + M * n;
    }
  };
  add();
  return result;
}

int main() {
  rex_host<int *, 3> host = {4, {1, 2, 3}};
  if (host.method() != 6 + 12)
    return 1;
  if (host.tasks(10) != 60 + 30 + 3)
    return 2;
  if (host.called(10) != 70)
    return 5;
  if (host.aliases(10) != 60)
    return 6;
  rex_host<rex_pair<char, double>, 2> pair = {5, 6};
  if (pair.sizes() != 115)
    return 3;
  rex_host<rex_number<4>, 4> number = {8};
  return number.more(2) == 16 ? 0 : 4;
}
