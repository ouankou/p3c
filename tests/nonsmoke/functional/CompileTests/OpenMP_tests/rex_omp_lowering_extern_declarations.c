// Variables and functions of the file that blocks declare.  This file is also
// compiled as C++.
#include <stdio.h>

int first = 1;
int numbers[3] = {1, 2, 3};
static int hidden = 4;
static int next(int n) { return n + 1; }

// Declared in the region
static int inside(int n) {
  int sum = 0;
#pragma omp parallel num_threads(2)
  {
    extern int first, last;
    extern int after[], numbers[3];
    extern int (*function)(int);
    int twice(int), half(int n);
#pragma omp single
    {
      int next(int);
      last += n;
      sum = first + last + after[1] + numbers[2] + function(n) + half(n) +
            next(twice(n));
    }
  }
  return sum;
}

// Declared in front of the region
static int around(int n) {
  extern int first, last;
  extern int after[], numbers[3], later[3];
  extern int (*function)(int);
  int twice(int);
  int sum = 0;
#pragma omp parallel for reduction(+ : sum) num_threads(2)
  for (int i = 0; i < 3; i++) {
    int (*whole)[3] = &later;
    sum += first + last * i + after[i] + numbers[i] + (*whole)[i];
    sum += sizeof(later) / sizeof(later[0]) + function(i) + twice(n);
  }
  return sum;
}

// Declared in both, in several regions
static int again(int n) {
  extern int last;
  int sum = last;
#pragma omp parallel num_threads(1)
  {
    extern int last, hidden;
    last = hidden + n;
#pragma omp task
    {
      extern int hidden;
      hidden++;
    }
  }
#pragma omp parallel for num_threads(1) reduction(+ : sum)
  for (int i = 0; i < 2; i++) {
    int next(int);
    extern int last;
    {
      int last = 100;
      sum += last;
    }
    sum += next(last) + hidden;
  }
  return sum;
}

int last = 2;
int after[3] = {10, 20, 30};
int later[3] = {4, 5, 6};
int twice(int n) { return 2 * n; }
int half(int n) { return n / 2; }
int (*function)(int) = next;

int main(void) {
  printf("%d\n", inside(4));
  printf("%d\n", around(1));
  printf("%d\n", again(5));
  printf("%d %d\n", last, hidden);
  return 0;
}
