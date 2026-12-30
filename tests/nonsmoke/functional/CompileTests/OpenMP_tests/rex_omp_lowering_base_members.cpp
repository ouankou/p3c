// Regions that use members of base classes that depend on template parameters.
// Outside of the class they are members of the object that `this` points to.
#include <cstdio>

template <typename T> struct Root {
  T a = 1;
};

template <typename T> struct Base : Root<T> {
  T v = 2;
  static const int k = 5;
  static T shared;
  struct Inner {
    static const int z = 9;
  };
  static T same(T x) { return x; }
  T get() const { return v; }
  template <typename U> U add(U x) { return x + v; }
  virtual T kind() { return 10; }
};
template <typename T> T Base<T>::shared = 4;

template <typename T> T other(T x) { return x; }
template <int N> int constant() { return N; }

template <typename T> struct Derived : Base<T> {
  using Alias = Base<T>;
  using Inner = typename Base<T>::Inner;
  T w = 1;

  T kind() override { return 20; }

  T data() {
#pragma omp parallel num_threads(1)
    {
      Base<T>::v += w;
      this->v += 1;
      w = Base<T>::get() + Alias::v + Alias::get() + this->Base<T>::v;
    }
    return w;
  }

  T constants() {
    T r = 0;
#pragma omp parallel num_threads(1)
    {
      r += Base<T>::k + Base<T>::same(2) + Base<T>::shared;
      r += constant<Base<T>::k>() + Inner::z + Base<T>::Inner::z;
      constexpr int c = Base<T>::k;
      static_assert(Base<T>::k == 5, "");
      switch (c) {
      case Base<T>::k:
        r += 100;
      }
    }
    return r;
  }

  T unevaluated() const {
    T r = 0;
#pragma omp parallel num_threads(1)
    {
      T a[sizeof(Base<T>::v)];
      decltype(Base<T>::v) x = 1;
      a[0] = sizeof(Base<T>::v) + noexcept(Base<T>::v);
      r += a[0] + x;
    }
    return r;
  }

  T functions() {
    T r = 0;
#pragma omp parallel num_threads(1)
    r += Base<T>::kind() + 1000 * this->kind() + Base<T>::template add<T>(3);
    return r;
  }

  T addresses() {
    T r = 0;
#pragma omp parallel num_threads(1)
    {
      T Base<T>::*member = &Base<T>::v;
      T *object = &(Base<T>::v);
      r += this->*member + *object;
    }
    return r;
  }

  T lambdas() {
    T r = 0;
    auto with_object = [&](T x) {
#pragma omp parallel num_threads(1)
      r += Base<T>::v + x;
    };
    with_object(3);
    auto without = [](T x) {
      T t = 0;
#pragma omp parallel num_threads(1)
      t += Base<T>::k + x;
      return t;
    };
    return r + without(1);
  }

  static T no_object() {
    T r = 0;
#pragma omp parallel num_threads(1)
    r += Base<T>::k + Base<T>::same(4) + other<T>(1);
    return r;
  }

  T tasks() {
    T r = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task
    r = Base<T>::v + Base<T>::get();
    return r;
  }

  T outside();
};

// The parameter has another name here.
template <typename Q> Q Derived<Q>::outside() {
  Q r = 0;
#pragma omp parallel num_threads(1)
  {
    auto y = Base<Q>::v;
    auto z = Alias::v;
    r += y + z + Base<Q>::get();
  }
  return r;
}

// The parameter is the base class.
template <typename M> struct Mixed : M {
  int f() {
#pragma omp parallel num_threads(1)
    {
      M::v += 1;
      M::go();
      this->M::v += M::k;
    }
    return this->v;
  }
};
struct Mixin {
  int v = 1;
  static const int k = 7;
  void go() { v *= 3; }
};

struct Plain {
  int p = 4;
};
template <typename T> struct Two : Plain, Base<T> {
  T f() {
    T r = 0;
#pragma omp parallel num_threads(1)
    {
      Plain::p++;
      r = p + Plain::p + Base<T>::v;
    }
    return r;
  }
};

template <typename T> struct Special : Base<T> {
  T f() { return 0; }
};
template <typename T> struct Special<T *> : Base<T> {
  T f() {
    T r = 0;
#pragma omp parallel num_threads(1)
    r += Base<T>::v;
    return r;
  }
};
template <> struct Special<char> : Base<int> {
  int f() {
    int r = 0;
#pragma omp parallel num_threads(1)
    r += Base<int>::v + Base::v;
    return r;
  }
};

template <typename T> struct Outer {
  struct Nested : Base<T> {
    T f() {
      T r = 0;
#pragma omp parallel num_threads(1)
      r += Base<T>::v;
      return r;
    }
  };
  template <typename U> struct Template : Base<U> {
    T f() {
      T r = 0;
#pragma omp parallel num_threads(1)
      r += Base<U>::v + sizeof(T);
      return r;
    }
  };
};

namespace first {
template <typename T, int K = 3> struct Table {
  T v = 2;
  T w[K] = {1, 2, 3};
  T get() { return v; }
};
namespace second {
template <typename T> struct Count {
  T c = 4;
};
} // namespace second
template <typename T> struct Inside : Table<T>, second::Count<T> {
  T f() {
    T r = 0;
#pragma omp parallel num_threads(1)
    r += Table<T>::v + second::Count<T>::c + first::second::Count<T>::c;
    return r;
  }
};
} // namespace first
template <typename T> struct Named : first::Table<T>, first::second::Count<T> {
  T f() {
    T r = 0;
#pragma omp parallel for num_threads(2) reduction(+ : r)
    for (int i = 0; i < 3; i++)
      r += first::Table<T>::w[i] + this->first::template Table<T>::v +
           first::Table<T>::get() + first::second::Count<T>::c;
    return r;
  }
};
template <typename T, int K> struct Virtual : virtual first::Table<T, K> {
  T f() {
    T r = 0;
#pragma omp parallel for num_threads(2) reduction(+ : r)
    for (int i = 0; i < K; i++)
      r += ::first::Table<T, K>::w[i];
    return r;
  }
};

int main() {
  Derived<int> d;
  std::printf("%d\n", d.data());
  std::printf("%d\n", d.constants());
  std::printf("%d\n", d.unevaluated());
  std::printf("%d\n", d.functions());
  std::printf("%d\n", d.addresses());
  std::printf("%d\n", d.lambdas());
  std::printf("%ld\n", Derived<long>::no_object());
  std::printf("%d\n", d.tasks());
  std::printf("%d\n", d.outside());
  std::printf("%d\n", Mixed<Mixin>().f());
  std::printf("%d\n", Two<int>().f());
  std::printf("%d\n", Special<int *>().f());
  std::printf("%d\n", Special<char>().f());
  std::printf("%d\n", Outer<int>::Nested().f());
  std::printf("%d\n", Outer<int>::Template<long>().f());
  std::printf("%d\n", first::Inside<int>().f());
  std::printf("%d\n", Named<int>().f());
  std::printf("%d\n", Virtual<int, 3>().f());
  return 0;
}
