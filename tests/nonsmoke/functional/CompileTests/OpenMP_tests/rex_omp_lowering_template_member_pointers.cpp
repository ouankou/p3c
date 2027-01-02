// Pointers to members of the class template around a parallel region.  The name
// of the class without its arguments, as in `T rex_host::*`, is known only
// inside of the class.
namespace rex_space {
template <class T, int N> struct rex_host {
  T first;
  T second;
  int get(int x) const { return x + first + N; }
  template <class U> U scaled(U x) const { return x * second; }
  int inside(int n);
  int outside(int n);
};

template <class T, int N> int rex_host<T, N>::inside(int n) {
  int result = 0;
#pragma omp parallel num_threads(4) reduction(max : result)
  {
    T rex_host::*value = &rex_host::second;
    T rex_host<T, N>::*other = &rex_host<T, N>::first;
    int (rex_host::*function)(int) const = &rex_host::get;
    int (rex_host::*instance)(int) const = &rex_host::template scaled<int>;
    result = this->*value + 2 * this->*other + (this->*function)(n) +
             (this->*instance)(n);
  }
  return result;
}

template <class T, int N> int rex_host<T, N>::outside(int n) {
  int result = 0;
  T rex_host::*value = &rex_host::second;
  T rex_host<T, N>::*other = &rex_host<T, N>::first;
  T rex_host::*values[2] = {value, other};
  int (rex_host::*function)(int) const = &rex_host::get;
#pragma omp parallel num_threads(4) reduction(max : result)
  {
    result = this->*value + 2 * this->*values[1] + (this->*function)(n);
  }
#pragma omp parallel num_threads(4) firstprivate(value, other)
#pragma omp single
#pragma omp task shared(result) firstprivate(value, other)
  result += this->*value * (this->*other);
  return result;
}
} // namespace rex_space

// Here the name without arguments is the one of the partial specialization.
template <class T, int N> struct rex_host;
template <class T, int N> struct rex_host<T *, N> {
  T first;
  T second;
  int get(int x) const { return x + first + N; }
  int inside(int n);
  int outside(int n);
};

template <class U, int M> int rex_host<U *, M>::inside(int n) {
  int result = 0;
#pragma omp parallel for num_threads(4) reduction(+ : result)
  for (int i = 0; i < n; i++) {
    U rex_host::*value = i % 2 == 0 ? &rex_host::first : &rex_host::second;
    int (rex_host::*function)(int) const = &rex_host<U *, M>::get;
    result += this->*value + (this->*function)(i);
  }
  return result;
}

template <class U, int M> int rex_host<U *, M>::outside(int n) {
  int result = 0;
  U rex_host::*value = &rex_host::second;
  U rex_host::**which = &value;
  int (rex_host::*function)(int) const = &rex_host::get;
#pragma omp parallel num_threads(4) reduction(max : result)
  {
    result = this->*value + 2 * this->**which + (this->*function)(n);
  }
  return result;
}

int main() {
  rex_space::rex_host<int, 3> host = {5, 7};
  if (host.inside(10) != 7 + 10 + 18 + 70)
    return 1;
  if (host.outside(10) != 7 + 10 + 18 + 35)
    return 2;
  rex_host<long *, 4> special = {5, 7};
  if (special.inside(4) != 24 + 6 + 36)
    return 3;
  return special.outside(10) == 21 + 19 ? 0 : 4;
}
