// Regions with local classes and lambdas as arguments of templates
#include <cstdio>

template <typename T> int size() { return sizeof(T); }
template <typename T> int get(T value) { return value.a; }
template <typename T> struct box {
  T value;
  int get() const { return value.a; }
};
template <typename F> int by_value(F function) { return function(3); }
template <typename F> int by_reference(F &&function) { return function(3); }
template <typename F> void each(int *first, int *last, F function) {
  for (; first != last; ++first)
    function(*first);
}

static int classes(int start) {
  int sum = 0;
#pragma omp parallel num_threads(4) reduction(+ : sum) firstprivate(start)
  {
    struct local {
      int a;
      int b[3];
    };
    box<local> one = {{start, {}}};
    sum += size<local>() / sizeof(int) + size<box<local>>() / sizeof(int);
    sum += get<local>(local{5, {}}) + get(local{6, {}}) + one.get();
  }
  return sum;
}

static int lambdas(int factor) {
  int list[8] = {1, 2, 3, 4, 5, 6, 7, 8}, sum = 0, count = 0;
#pragma omp parallel for reduction(+ : sum) shared(count) num_threads(4)
  for (int i = 0; i < 8; i++) {
    sum += by_value([](int x) { return x + 1; });
    sum += by_value([&](int x) { return x * factor + list[i]; });
    auto scale = [=](int x) { return x * factor + i; };
    sum += by_reference(scale) + by_reference([&](int x) {
#pragma omp atomic
             count += x;
             return 1;
           });
  }
#pragma omp parallel num_threads(4)
#pragma omp single
  for (int i = 0; i < 8; i += 4)
#pragma omp task firstprivate(i)
    each(list + i, list + i + 4, [factor](int &x) { x *= factor; });
  for (int x : list)
    sum += x;
  return sum + count;
}

static int device(int start) {
  int list[4] = {1, 2, 3, 4}, sum = start;
#pragma omp target map(tofrom : sum, list)
  {
    auto add = [&sum](int x) { sum += x; };
    int factor = 2;
    for (int i = 0; i < 4; i++) {
      add(list[i]);
      auto scale = [&list, factor, i]() { list[i] *= factor; };
      scale();
    }
  }
  return sum * 100 + list[0] + list[3];
}

static int device_copies(int factor) {
  int list[2] = {1, 2}, sum = 0;
#pragma omp target map(tofrom : sum, factor, list)
  {
    auto by_default = [=](int x) { return x * factor + list[1]; };
    auto by_name = [factor, list](int x) { return x * factor + list[1]; };
    auto shared = [&](int x) { return x * factor + list[1]; };
    factor = 5;
    list[1] = 7;
    sum = by_default(3) * 10000 + by_name(3) * 100 + shared(3);
  }
  return sum;
}

int main() {
  std::printf("%d %d %d %d\n", classes(7), lambdas(3), device(5),
              device_copies(2));
  return 0;
}
