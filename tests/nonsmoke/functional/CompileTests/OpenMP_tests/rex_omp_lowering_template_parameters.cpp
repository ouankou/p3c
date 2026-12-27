// The outlined functions of a template, and the structures for the arguments of
// its tasks, get the parameters that the region can name. Every use of them
// lists all arguments, so that a pack has to be the last one.
#include <cstdio>
#include <tuple>
#include <type_traits>

template <class... Ts, class U> static int before(U value) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
  result = value + (int)sizeof...(Ts);
  return result;
}

template <class... Ts> struct Holder {
  std::tuple<Ts...> values;
  template <class U, int N> int add(U value) {
    int result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
    result = value + std::get<N>(values);
    return result;
  }
};

// The type of a parameter can depend on the pack ahead of it.
template <class... Ts,
          std::enable_if_t<(sizeof...(Ts) > 0), int> NotUsed = 0>
static int behind(int value) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
  result = value + (int)sizeof...(Ts);
  return result;
}
template <int... Ns, int M> static int pick(int (&list)[M]) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, list)
#pragma omp single
#pragma omp task shared(result, list)
  {
    int all[] = {Ns...};
    result = all[1] + list[M - 1] + (int)sizeof...(Ns);
  }
  return result;
}
template <template <class> class... Cs, class T> static T shapes(T value) {
  T result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
  result = value + (int)sizeof...(Cs);
  return result;
}

// Parameters without a name
template <class T, std::enable_if_t<std::is_integral<T>::value, int> = 0>
static T next(T value) {
  T result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
  result = value + 1;
  return result;
}
template <class T, class = std::enable_if_t<std::is_floating_point<T>::value>>
static double next(T value) {
  double result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
  result = value + 1;
  return result;
}
template <class... Ts> struct AllIntegers {
  static const bool value = true;
};
template <class... Ts, std::enable_if_t<AllIntegers<Ts...>::value, int> = 0>
static int count(Ts... values) {
  int result = 0, sum = 0;
  int list[] = {values...};
  for (int value : list)
    sum += value;
#pragma omp parallel num_threads(2) shared(result, sum)
#pragma omp single
#pragma omp task shared(result) firstprivate(sum)
  result = sum + (int)sizeof...(Ts);
  return result;
}
template <class T, template <class> class, int> struct Unnamed {
  static T run(T value) {
    T result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
    result = value + 2;
    return result;
  }
};

// The header of `C` depends on the pack
template <auto... Vs> struct Values {
  static const int count = sizeof...(Vs);
};
template <class... Ts, template <Ts...> class C = Values>
static int header(int value) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
  result = value + (int)sizeof...(Ts);
  return result;
}

// Function parameters without a name
template <class T> static int unused(T, int, int value = 4) {
  int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  result += value;
  return result;
}

template <class T> struct Box {
  T value;
  static const int count = 2;
};
template <template <class> class B> static int members(int value) {
  int result = 0;
  B<int> box = {value};
#pragma omp parallel num_threads(2) reduction(+ : result)
  result += box.value + B<char>::count;
  return result;
}

int main() {
  Holder<int, long> holder = {std::tuple<int, long>(3, 4)};
  std::printf("%d %d\n", before<int, char, long>(5), holder.add<int, 1>(6));
  std::printf("%d %g %d\n", next(5), next(1.5), count(5, 6, 7));
  std::printf("%d\n", Unnamed<int, std::is_void, 3>::run(1));
  int list[] = {1, 2, 9};
  std::printf("%d %d %d\n", behind<int, char>(5), pick<4, 5>(list),
              shapes<std::is_void, std::is_const>(3));
  std::printf("%d %d %d\n", header<int, char>(5), unused(1.5, 2),
              members<Box>(3));
}
