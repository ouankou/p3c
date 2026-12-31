// Casts in every notation, and the operators that ask for the size, the
// alignment or the exceptions of something
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
using size = long;
typedef double real;
enum color { red, green };
enum class shade { light, dark = 7 };
namespace types {
using number = short;
struct holder {
  using inner = unsigned;
  enum { limit = 4 };
};
} // namespace types
struct flag {
  bool on;
  operator bool() const { return on; }
};
struct number {
  int v;
  explicit operator long() const { return v; }
};
int over(long);
long over(int);
template <typename T> int use(T t, int n) {
  int r = 0;
  (void)(int(n) > 1);
#pragma omp parallel if (int(n) > 1)
  ;
  (void)(int(n) > 1);
#pragma acc parallel if (int(n) > 1)
  ;
  (void)(long(n) + int(n));
#pragma omp parallel if (long(n) + int(n))
  ;
  (void)(long(n) + int(n));
#pragma acc parallel if (long(n) + int(n))
  ;
  return r;
}
int f(int n, double x, const char *text, void *p, flag c, number z) {
  int r = 0;
  char i = 1;
  (void)(int(x));
#pragma omp parallel if (int(x))
  ;
  (void)(int(x));
#pragma acc parallel if (int(x))
  ;
  (void)(long(n) > 1);
#pragma omp parallel if (long(n) > 1)
  ;
  (void)(long(n) > 1);
#pragma acc parallel if (long(n) > 1)
  ;
  (void)(double(n) / 3 > x);
#pragma omp parallel if (double(n) / 3 > x)
  ;
  (void)(double(n) / 3 > x);
#pragma acc parallel if (double(n) / 3 > x)
  ;
  (void)(unsigned(n) < 3u);
#pragma omp parallel if (unsigned(n) < 3u)
  ;
  (void)(unsigned(n) < 3u);
#pragma acc parallel if (unsigned(n) < 3u)
  ;
  (void)(bool(n));
#pragma omp parallel if (bool(n))
  ;
  (void)(bool(n));
#pragma acc parallel if (bool(n))
  ;
  (void)(char(n) == 'a');
#pragma omp parallel if (char(n) == 'a')
  ;
  (void)(char(n) == 'a');
#pragma acc parallel if (char(n) == 'a')
  ;
  (void)(int(2.5));
#pragma omp parallel if (int(2.5))
  ;
  (void)(int(2.5));
#pragma acc parallel if (int(2.5))
  ;
  (void)(int{3} > 2);
#pragma omp parallel if (int{3} > 2)
  ;
  (void)(int{3} > 2);
#pragma acc parallel if (int{3} > 2)
  ;
  (void)(std::size_t(n) < sizeof(int));
#pragma omp parallel if (std::size_t(n) < sizeof(int))
  ;
  (void)(std::size_t(n) < sizeof(int));
#pragma acc parallel if (std::size_t(n) < sizeof(int))
  ;
  (void)(std::size_t{2} < 3);
#pragma omp parallel if (std::size_t{2} < 3)
  ;
  (void)(std::size_t{2} < 3);
#pragma acc parallel if (std::size_t{2} < 3)
  ;
  (void)(size(n) > 1);
#pragma omp parallel if (size(n) > 1)
  ;
  (void)(size(n) > 1);
#pragma acc parallel if (size(n) > 1)
  ;
  (void)(size{3});
#pragma omp parallel if (size{3})
  ;
  (void)(size{3});
#pragma acc parallel if (size{3})
  ;
  (void)(real(n) < x);
#pragma omp parallel if (real(n) < x)
  ;
  (void)(real(n) < x);
#pragma acc parallel if (real(n) < x)
  ;
  (void)(real{1.5} < x);
#pragma omp parallel if (real{1.5} < x)
  ;
  (void)(real{1.5} < x);
#pragma acc parallel if (real{1.5} < x)
  ;
  (void)(std::int64_t(n) * n);
#pragma omp parallel if (std::int64_t(n) * n)
  ;
  (void)(std::int64_t(n) * n);
#pragma acc parallel if (std::int64_t(n) * n)
  ;
  (void)(types::number(n));
#pragma omp parallel if (types::number(n))
  ;
  (void)(types::number(n));
#pragma acc parallel if (types::number(n))
  ;
  (void)(types::number{3});
#pragma omp parallel if (types::number{3})
  ;
  (void)(types::number{3});
#pragma acc parallel if (types::number{3})
  ;
  (void)(types::holder::inner(n));
#pragma omp parallel if (types::holder::inner(n))
  ;
  (void)(types::holder::inner(n));
#pragma acc parallel if (types::holder::inner(n))
  ;
  (void)(color(n) == red);
#pragma omp parallel if (color(n) == red)
  ;
  (void)(color(n) == red);
#pragma acc parallel if (color(n) == red)
  ;
  (void)(int(red) + int(shade::dark));
#pragma omp parallel if (int(red) + int(shade::dark))
  ;
  (void)(int(red) + int(shade::dark));
#pragma acc parallel if (int(red) + int(shade::dark))
  ;
  (void)(shade(n) == shade::light);
#pragma omp parallel if (shade(n) == shade::light)
  ;
  (void)(shade(n) == shade::light);
#pragma acc parallel if (shade(n) == shade::light)
  ;
  (void)(over(long(n)));
#pragma omp parallel if (over(long(n)))
  ;
  (void)(over(long(n)));
#pragma acc parallel if (over(long(n)))
  ;
  (void)(over(int(x)));
#pragma omp parallel if (over(int(x)))
  ;
  (void)(over(int(x)));
#pragma acc parallel if (over(int(x)))
  ;
  (void)(over(size(n)));
#pragma omp parallel if (over(size(n)))
  ;
  (void)(over(size(n)));
#pragma acc parallel if (over(size(n)))
  ;
  (void)((int)long(n));
#pragma omp parallel if ((int)long(n))
  ;
  (void)((int)long(n));
#pragma acc parallel if ((int)long(n))
  ;
  (void)(long(int(x)));
#pragma omp parallel if (long(int(x)))
  ;
  (void)(long(int(x)));
#pragma acc parallel if (long(int(x)))
  ;
  (void)(int(n + 1) * 2);
#pragma omp parallel if (int(n + 1) * 2)
  ;
  (void)(int(n + 1) * 2);
#pragma acc parallel if (int(n + 1) * 2)
  ;
  (void)(float(x) > 1.0f);
#pragma omp parallel if (float(x) > 1.0f)
  ;
  (void)(float(x) > 1.0f);
#pragma acc parallel if (float(x) > 1.0f)
  ;
  (void)((unsigned)(n) + unsigned(n));
#pragma omp parallel if ((unsigned)(n) + unsigned(n))
  ;
  (void)((unsigned)(n) + unsigned(n));
#pragma acc parallel if ((unsigned)(n) + unsigned(n))
  ;
  (void)(alignof(double));
#pragma omp parallel if (alignof(double))
  ;
  (void)(alignof(double));
#pragma acc parallel if (alignof(double))
  ;
  (void)(alignof(int) == __alignof__(int));
#pragma omp parallel if (alignof(int) == __alignof__(int))
  ;
  (void)(alignof(int) == __alignof__(int));
#pragma acc parallel if (alignof(int) == __alignof__(int))
  ;
  (void)(alignof(std::size_t) * n);
#pragma omp parallel if (alignof(std::size_t) * n)
  ;
  (void)(alignof(std::size_t) * n);
#pragma acc parallel if (alignof(std::size_t) * n)
  ;
  (void)(noexcept(n));
#pragma omp parallel if (noexcept(n))
  ;
  (void)(noexcept(n));
#pragma acc parallel if (noexcept(n))
  ;
  (void)(noexcept(over(n)) || n);
#pragma omp parallel if (noexcept(over(n)) || n)
  ;
  (void)(noexcept(over(n)) || n);
#pragma acc parallel if (noexcept(over(n)) || n)
  ;
  (void)(sizeof(int[2]));
#pragma omp parallel if (sizeof(int[2]))
  ;
  (void)(sizeof(int[2]));
#pragma acc parallel if (sizeof(int[2]))
  ;
  (void)(sizeof(double[2][3]) + n);
#pragma omp parallel if (sizeof(double[2][3]) + n)
  ;
  (void)(sizeof(double[2][3]) + n);
#pragma acc parallel if (sizeof(double[2][3]) + n)
  ;
  (void)(sizeof(types::number[types::holder::limit]));
#pragma omp parallel if (sizeof(types::number[types::holder::limit]))
  ;
  (void)(sizeof(types::number[types::holder::limit]));
#pragma acc parallel if (sizeof(types::number[types::holder::limit]))
  ;
  (void)(sizeof(char *[4]) > 3);
#pragma omp parallel if (sizeof(char *[4]) > 3)
  ;
  (void)(sizeof(char *[4]) > 3);
#pragma acc parallel if (sizeof(char *[4]) > 3)
  ;
  (void)(1.0e-3L < x);
#pragma omp parallel if (1.0e-3L < x)
  ;
  (void)(1.0e-3L < x);
#pragma acc parallel if (1.0e-3L < x)
  ;
  (void)(2.5l + n);
#pragma omp parallel if (2.5l + n)
  ;
  (void)(2.5l + n);
#pragma acc parallel if (2.5l + n)
  ;
  (void)((long double)n + 0.1L);
#pragma omp parallel if ((long double)n + 0.1L)
  ;
  (void)((long double)n + 0.1L);
#pragma acc parallel if ((long double)n + 0.1L)
  ;
  return r;
}
int g() { return use(2, 3); }
