#include <float.h>
#include <limits.h>
#include <stdio.h>

/* min and max start from the largest and the lowest value of the type. */
int main(void) {
  {
    signed char low = SCHAR_MAX, high = SCHAR_MIN, mid = 5, top = 5;
#pragma omp parallel for reduction(min : low, mid) reduction(max : high, top)
    for (int i = 0; i < 10; i++) {
      signed char value = i + 1;
      low = low < SCHAR_MAX ? low : SCHAR_MAX;
      high = high > SCHAR_MIN ? high : SCHAR_MIN;
      mid = value < mid ? value : mid;
      top = value > top ? value : top;
    }
    printf("signed char %d %d %d %d\n", low, high, mid, top);
  }
  {
    unsigned short low = USHRT_MAX, high = 0, mid = 5, top = 5;
#pragma omp parallel for reduction(min : low, mid) reduction(max : high, top)
    for (int i = 0; i < 10; i++) {
      unsigned short value = i + 1;
      low = low < USHRT_MAX ? low : USHRT_MAX;
      high = high > 0 ? high : 0;
      mid = value < mid ? value : mid;
      top = value > top ? value : top;
    }
    printf("unsigned short %d %d %d %d\n", low, high, mid, top);
  }
  {
    int low = INT_MAX, high = INT_MIN, mid = 5, top = 5;
#pragma omp parallel for reduction(min : low, mid) reduction(max : high, top)
    for (int i = 0; i < 10; i++) {
      int value = i + 1;
      low = low < INT_MAX ? low : INT_MAX;
      high = high > INT_MIN ? high : INT_MIN;
      mid = value < mid ? value : mid;
      top = value > top ? value : top;
    }
    printf("int %d %d %d %d\n", low, high, mid, top);
  }
  {
    unsigned long long low = ULLONG_MAX, high = 0, mid = 5, top = 5;
#pragma omp parallel for reduction(min : low, mid) reduction(max : high, top)
    for (int i = 0; i < 10; i++) {
      unsigned long long value = i + 1;
      low = low < ULLONG_MAX ? low : ULLONG_MAX;
      high = high > 0 ? high : 0;
      mid = value < mid ? value : mid;
      top = value > top ? value : top;
    }
    printf("unsigned long long %llu %llu %llu %llu\n", low, high, mid, top);
  }
  {
    float low = FLT_MAX, high = -FLT_MAX, mid = 5, top = 5;
#pragma omp parallel for reduction(min : low, mid) reduction(max : high, top)
    for (int i = 0; i < 10; i++) {
      float value = i + 1;
      low = low < FLT_MAX ? low : FLT_MAX;
      high = high > -FLT_MAX ? high : -FLT_MAX;
      mid = value < mid ? value : mid;
      top = value > top ? value : top;
    }
    printf("float %g %g %g %g\n", low, high, mid, top);
  }
  {
    double low = DBL_MAX, high = -DBL_MAX, mid = 5, top = 5;
#pragma omp parallel for reduction(min : low, mid) reduction(max : high, top)
    for (int i = 0; i < 10; i++) {
      double value = i + 1;
      low = low < DBL_MAX ? low : DBL_MAX;
      high = high > -DBL_MAX ? high : -DBL_MAX;
      mid = value < mid ? value : mid;
      top = value > top ? value : top;
    }
    printf("double %g %g %g %g\n", low, high, mid, top);
  }
  return 0;
}
