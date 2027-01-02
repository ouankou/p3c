// Clauses that call function templates
#include <cstdio>

template <typename Number> Number half(Number number) { return number / 2; }
template <typename Number>
const Number &larger(const Number &a, const Number &b) {
  return a < b ? b : a;
}
template <typename Number> Number &next(Number &number) { return ++number; }
template <typename Number, int size> int length(Number (&)[size]) {
  return size;
}
template <typename Result, typename Number>
Result apply(Result (*function)(Number), Number number) {
  return function(number);
}
template <typename Number> struct Range {
  Number first, last;
  Number size() const { return last - first; }
};
template <typename Number> Range<Number> range(Number first, Number last) {
  return {first, last};
}
// Only the first template takes a number.
template <typename Number> Number limit(Number number) {
  return number > 4 ? 4 : number;
}
template <typename Number> Number limit(const Range<Number> &range) {
  return limit(range.size());
}
struct Settings {
  int threads;
  template <typename Number> Number scaled(Number factor) const {
    return threads * factor;
  }
  template <typename Number> static Number twice(Number number) {
    return 2 * number;
  }
};
template <typename Number> struct Team {
  Number threads;
  template <typename Factor> Factor scaled(Factor factor) const {
    return threads * factor;
  }
  template <typename Factor> static Factor twice(Factor factor) {
    return 2 * factor;
  }
  int run(int number) const {
    int count = 0;
#pragma omp parallel num_threads(scaled(2)) if (this -> scaled(0.5) == 1)
#pragma omp critical
    ++count;
#pragma omp parallel num_threads(half(number)) if (twice(number) > number)
#pragma omp critical
    ++count;
    return count;
  }
};
struct Offset {
  int value;
};
template <typename Number> Number operator+(Offset offset, Number number) {
  return offset.value + number;
}
int cube(int number) { return number * number * number; }
// What these return isn't clear without their instances.
template <typename Number> auto third(Number number) { return number / 3; }
template <typename Number> struct Same {
  using Type = Number;
};
template <typename Number>
typename Same<Number>::Type same(Number number, int = 0) {
  return number;
}
int chosen(int number) { return number; }
double chosen(double number) { return number + 1; }

int main() {
  int n = 6;
  double x = 4.5;
  int values[3] = {1, 2, 3};
  Settings settings = {2};
  Offset offset = {1};
  // Sage only has the instances of classes that ordinary code uses.
  const Range<int> three = {1, 4};
  int threads = 0;

#pragma omp parallel num_threads(half(n))
#pragma omp critical
  ++threads;
  std::printf("half %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(larger(n / 3, 1)) if (larger(x, 1.0) > 4)
#pragma omp critical
  ++threads;
  std::printf("two %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(larger(n, 2) - 1) if (half(x) > 2)
#pragma omp critical
  ++threads;
  std::printf("larger %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(next(n) - 4)
#pragma omp critical
  ++threads;
  std::printf("next %d %d\n", threads, n);

  threads = 0;
#pragma omp parallel num_threads(length(values)) if (apply(cube, 2) == 8)
#pragma omp critical
  ++threads;
  std::printf("length %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(range(2, n).size())
#pragma omp critical
  ++threads;
  std::printf("range %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(limit(n) - 1) if (three.size() == 3)
#pragma omp critical
  ++threads;
  std::printf("limit %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(settings.scaled(                              \
        2)) if (settings.scaled(0.5) == 1 && settings.twice(n) > n)
#pragma omp critical
  ++threads;
  std::printf("scaled %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(offset + 2) if (offset + 0.5 > 1)
#pragma omp critical
  ++threads;
  std::printf("offset %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(third(n) + 1) if (third(n) * 2 > 3)
#pragma omp critical
  ++threads;
  std::printf("third %d\n", threads);

  threads = 0;
#pragma omp parallel num_threads(chosen(same(3))) if (-same(x) < 0)
#pragma omp critical
  ++threads;
  std::printf("chosen %d\n", threads);

  std::printf("team %d\n", Team<int>{2}.run(6));

  int sum = 0;
#pragma omp parallel for schedule(dynamic, half(4)) reduction(+ : sum)         \
    num_threads(larger(half(n), 2))
  for (int i = 0; i < 20; ++i)
    sum += i;
  std::printf("chunk %d\n", sum);

  sum = 0;
#pragma omp parallel for schedule(static, larger(half(n), 1))                  \
    reduction(+ : sum) num_threads(2)
  for (int i = 0; i < 20; ++i)
    sum += i * n;
  std::printf("static %d\n", sum);

  sum = 0;
#pragma omp parallel num_threads(4)
#pragma omp single
  for (int i = 0; i < 8; ++i) {
#pragma omp task firstprivate(i) shared(sum) if (half(i) > 1)                  \
    final(larger(i, 5) > 6) priority(limit(i))
#pragma omp atomic
    sum += i;
  }
  std::printf("tasks %d\n", sum);

  sum = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp taskloop grainsize(larger(half(n), 2)) reduction(+ : sum)
  for (int i = 0; i < 20; ++i)
    sum += i;
  std::printf("taskloop %d\n", sum);
  return 0;
}
