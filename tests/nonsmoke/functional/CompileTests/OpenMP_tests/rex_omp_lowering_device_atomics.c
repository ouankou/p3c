// Atomic operations in kernels.
#include <stdio.h>

struct totals {
  int count;
  double sum[3];
};

void updates(void) {
  int n = 100, x = 0, y = 1000;
  long l = 0;
  double d = 0;
  float f = 100;
  unsigned u = 0;
  unsigned char uc = 0;
  short sh = 0;
#pragma omp target teams distribute parallel for                               \
    map(tofrom : x, y, l, d, f, u, uc, sh)
  for (int i = 0; i < n; i++) {
#pragma omp atomic update
    x += i;
#pragma omp atomic
    y--;
#pragma omp atomic
    l = l + i;
#pragma omp atomic
    d += 0.5;
#pragma omp atomic
    f -= 0.25f;
#pragma omp atomic
    u |= 1u << (i % 31);
#pragma omp atomic seq_cst
    uc ^= (unsigned char)i;
#pragma omp atomic
    sh = 3 + sh;
  }
  printf("updates %d %d %ld %g %g %u %d %d\n", x, y, l, d, f, u, uc, sh);
}

void parts_of_objects(void) {
  int n = 400, histogram[7] = {0};
  struct totals s = {0, {0, 0, 0}};
#pragma omp target teams distribute parallel for map(tofrom : s, histogram)
  for (int i = 0; i < n; i++) {
#pragma omp atomic
    s.count++;
#pragma omp atomic
    s.sum[i % 3] += i;
#pragma omp atomic
    histogram[(i * 5) % 7] = histogram[(i * 5) % 7] + 2;
  }
  printf("parts %d %g %g %g %d %d\n", s.count, s.sum[0], s.sum[1], s.sum[2],
         histogram[0], histogram[6]);
}

void other_forms(void) {
  int n = 400, seen[400] = {0}, next = 0, max = -1, last = 0, wrong = 0, ok = 1;
#pragma omp target teams distribute parallel for                               \
    map(tofrom : seen, next, max, last, wrong)
  for (int i = 0; i < n; i++) {
    int k, v;
#pragma omp atomic capture
    {
      k = next;
      next = next + 1;
    }
#pragma omp atomic
    seen[k] += 1;
#pragma omp atomic compare release fail(acquire)
    if (max < i)
      max = i;
#pragma omp atomic write release
    last = 5;
#pragma omp atomic read acquire
    v = last;
    if (v != 5) {
#pragma omp atomic
      wrong++;
    }
  }
  for (int i = 0; i < n; i++)
    ok &= seen[i] == 1;
#pragma omp target teams distribute parallel for map(tofrom : next, seen)
  for (int i = 0; i < 100; i++) {
    int k;
#pragma omp atomic capture
    k = --next;
    seen[k] = 0;
  }
  for (int i = 0; i < n; i++)
    ok &= seen[i] == (i < 300);
  printf("forms %d %d %d %d %d\n", ok, max, last, wrong, next);
}

// Another thread can change the object while a thread computes a new value.  The
// update repeats then, but the operands are evaluated once.
void operands_with_side_effects(void) {
  int n = 20000, sum = 0, last = 0, max = 0, wrong = 0;
#pragma omp target teams distribute parallel for                               \
    map(tofrom : sum, last, max, wrong)
  for (int i = 0; i < n; i++) {
    int a = 1, b = 1, c = 1, d = 1, old;
#pragma omp atomic
    sum = sum + a++;
#pragma omp atomic
    sum = b++ + sum;
#pragma omp atomic
    sum += c++;
#pragma omp atomic capture
    {
      old = last;
      last = d++;
    }
#pragma omp atomic compare
    max = max < i ? i : max;
    if (a != 2 || b != 2 || c != 2 || d != 2 || old < 0 || old > 1) {
#pragma omp atomic
      wrong++;
    }
  }
  printf("operands %d %d %d %d\n", sum, last, max, wrong);
}

void objects_with_side_effects(void) {
  int n = 20000, wrong = 0, set[4] = {0, 0, 0, 0};
  int counts[4] = {0, 0, 0, 0}, steps[4] = {0, 0, 0, 0};
  double sums[4] = {0, 0, 0, 0};
#pragma omp target teams distribute parallel for                               \
    map(tofrom : wrong, counts, steps, sums, set)
  for (int i = 0; i < n; i++) {
    int a = i % 4, b = i % 4, c = i % 4, d = i % 4, e = i % 4, old;
    double *next = sums + i % 4;
#pragma omp atomic
    counts[a++] += 1;
#pragma omp atomic
    steps[b++]++;
#pragma omp atomic capture
    old = --steps[c++];
#pragma omp atomic capture
    old = steps[d++]++;
#pragma omp atomic
    *next++ += i % 4 + 0.5;
#pragma omp atomic write
    set[e++] = i % 4;
    if (a != i % 4 + 1 || b != a || c != a || d != a || e != a ||
        next != sums + a || old < 0 || old > n) {
#pragma omp atomic
      wrong++;
    }
  }
  for (int i = 0; i < 4; i++)
    printf("objects %d %d %g %d\n", counts[i], steps[i], sums[i], set[i]);
  printf("objects %d\n", wrong);
}

// Equal representations, not equal values
void representations(void) {
  double zero = 0, negative_zero = -zero, x = 0, y = 0;
  double nan = zero / zero, u = nan, v = nan;
  double w = 1;
  float a = 1.5f, b = 1.5f;
#pragma omp target map(tofrom : x, u, a)
  {
#pragma omp atomic compare
    if (x == negative_zero) {
      x = 5;
    }
#pragma omp atomic compare
    u = u == nan ? 7 : u;
#pragma omp atomic compare
    if (a == 1.5f) {
      a = 2;
    }
  }
#pragma omp parallel num_threads(2)
  {
#pragma omp atomic compare
    if (y == negative_zero) {
      y = 5;
    }
#pragma omp atomic compare
    v = v == nan ? 7 : v;
    // Another comparison is an ordinary one.
#pragma omp atomic compare
    if (w == 1) {
      w = zero == negative_zero;
    }
#pragma omp atomic compare
    if (b == 1.5f) {
      b = 2;
    }
  }
  printf("representations %g %g %g %g %g %g %g\n", x, y, u, v, w, a, b);
}

// The names of the generated variables must not hide those of the program.
void names(void) {
  int object = 0, old_value = 1, new_value = 2, operand = 3, captured = 0;
  int _dev_old_value = 4, _dev_object = 0;
#pragma omp target map(tofrom : object, old_value, new_value, operand,         \
                           captured, _dev_object)
  {
#pragma omp atomic
    object += old_value + new_value;
#pragma omp atomic capture
    captured = _dev_object += operand + _dev_old_value;
#pragma omp atomic
    old_value *= 5;
#pragma omp atomic write
    new_value = operand;
  }
  printf("names %d %d %d %d %d\n", object, old_value, new_value, captured,
         _dev_object);
}

int main(void) {
  updates();
  parts_of_objects();
  other_forms();
  operands_with_side_effects();
  objects_with_side_effects();
  representations();
  names();
  return 0;
}
