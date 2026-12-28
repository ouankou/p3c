// Inside of a class template, its name means the class with its arguments.
#include <cstdio>

template <typename T, int N = 2> class buffer {
  T values[N];

public:
  buffer(T first) {
    for (int i = 0; i < N; ++i)
      values[i] = first + T(i);
  }
  // Parameters, pointers, local variables and results with the own name
  T sum(const buffer &other, buffer *third) const {
    T result = T(0);
    buffer copy(other);
#pragma omp parallel for num_threads(2) reduction(+ : result) firstprivate(copy)
    for (int i = 0; i < N; ++i) {
      buffer local(copy.values[i]);
      result +=
          values[i] + other.values[i] + third->values[i] + local.values[0];
    }
    return result;
  }
  T with(const buffer<T, N + 1> &longer) const {
    T result = T(0);
#pragma omp parallel num_threads(2) reduction(+ : result)
    {
#pragma omp single
      result += longer.last() + values[0];
    }
    return result;
  }
  T last() const { return values[N - 1]; }

  struct cursor {
    buffer *owner;
    int position;
    T step(cursor &other) {
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(other)
      {
        cursor *self = &other;
        self->position = 1;
        buffer *mine = other.owner;
        mine->values[0] += T(5);
      }
      return other.owner->values[other.position] + owner->values[position];
    }
  };
  cursor begin() { return cursor{this, 0}; }
};

template <typename T> struct outer {
  T value = T(3);
  template <typename U> struct inner {
    U other = U(4);
    T add(inner &second, outer &third, typename outer::template inner<T> last) {
      T result = T(0);
#pragma omp parallel num_threads(2) reduction(+ : result) firstprivate(last)
      {
        inner copy = second;
        result += T(copy.other) + third.value + last.other + T(other);
      }
      return result;
    }
  };
};

template <typename T> struct pairs {
  T a, b;
};
template <typename T> struct pairs<T *> {
  T a = T(1), b = T(2);
  T add(pairs &other) {
    T result = T(0);
#pragma omp parallel num_threads(2) reduction(+ : result)
    result += a + other.b;
    return result;
  }
};

int main() {
  buffer<int> x(1), y(10), z(100);
  buffer<int, 3> w(7);
  std::printf("%d %d\n", x.sum(y, &z), x.with(w));
  buffer<double, 4> d(0.5), e(1.5), f(2.5);
  std::printf("%g\n", d.sum(e, &f));
  auto first = x.begin(), second = y.begin();
  std::printf("%d\n", first.step(second));
  outer<int> o;
  outer<int>::inner<long> i, k;
  std::printf("%d\n", i.add(k, o, outer<int>::inner<int>()));
  pairs<int *> p, q;
  std::printf("%d\n", p.add(q));
}
