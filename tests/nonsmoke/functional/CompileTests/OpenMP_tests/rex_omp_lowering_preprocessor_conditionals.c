#include <stdio.h>

// Conditionals of the preprocessor can have some lines of a region only.

#define TWO 2

static int directiveAlone(int n) {
  int sum = 0;
#ifdef _OPENMP
#pragma omp parallel for reduction(+ : sum)
#endif
  for (int i = 0; i < n; ++i)
    sum += i;
#ifdef _OPENMP
#pragma omp parallel
#endif
  {
#ifdef _OPENMP
#pragma omp single
#endif
    {
      sum += 3;
    }
  }
  return sum;
}

static int directives(int n) {
  int sum = 0;
#if TWO > 1
#pragma omp parallel for reduction(+ : sum) num_threads(2)
#else
#pragma omp parallel for reduction(+ : sum) num_threads(3)
#endif
  for (int i = 0; i < n; ++i)
    sum += i;
  return sum;
}

static int loops(int n) {
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  // between the directive and the loop
#ifdef TWO
  for (int i = 0; i < n; ++i)
#else
  for (int i = 1; i < n; i += 2)
#endif
    sum += i; // behind the loop

#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < n; ++i)
#ifndef TWO
    sum += 1;
#elif TWO == 2
    sum += 2;
#else
    sum += 3;
#endif
  sum += 1;
  return sum;
}

static int blocks(int n) {
  int sum = 0;
#pragma omp parallel
#pragma omp single
#ifdef TWO
  {
    sum = 4;
#else
  {
    sum = 5;
#endif
  }

#ifdef TWO
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < n; ++i) {
#if TWO == 1
    sum -= i;
#endif
    sum += i;
  }
#else
  sum = 0;
#endif
  return sum;
}

static int sections(void) {
  int sum = 0;
#ifdef _OPENMP
#pragma omp parallel sections reduction(+ : sum)
#endif
  {
#ifdef _OPENMP
#pragma omp section
#endif
    sum += 1;
#ifdef _OPENMP
#pragma omp section
#endif
    sum += 2;
#if TWO == 3
#pragma omp section
    sum += 4;
#endif
  }
#pragma omp parallel sections reduction(+ : sum)
#ifdef TWO
  {
    sum += 8;
#pragma omp section
    sum += 16;
  }
#endif
  return sum;
}

int main(void) {
  printf("%d\n", directiveAlone(20));
  printf("%d\n", directives(20));
  printf("%d\n", loops(20));
  printf("%d\n", blocks(20));
  printf("%d\n", sections());
  return 0;
}
