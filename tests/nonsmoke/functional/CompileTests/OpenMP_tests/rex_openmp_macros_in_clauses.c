// The output keeps the macros in clauses, also those that stand for several
// items. Each directive has its output in the comment above it.

#define ONE a
#define LIST a, b
#define THREADS 4
#define OUTER THREADS
#define SECTION values[0 : count]
#define PLUS +
#define EMPTY
#define PRIVATE private(a)

void lists(int count) {
  int a = 1, b = 2, c = 3;
// #pragma omp parallel private(ONE)
#pragma omp parallel private(ONE)
  a = 1;
// #pragma omp parallel private(LIST)
#pragma omp parallel private(LIST)
  a = b = 1;
// #pragma omp parallel private(LIST,c)
#pragma omp parallel private(LIST, c)
  a = b = c = 1;
// #pragma omp parallel private(c,LIST) num_threads(THREADS)
#pragma omp parallel private(c, LIST) num_threads(THREADS)
  a = b = c = 1;
// #pragma omp parallel private(a,b)
#pragma omp parallel private(EMPTY a, b)
  a = b = 1;
// #pragma omp parallel firstprivate(LIST) allocate(LIST)
#pragma omp parallel firstprivate(LIST) allocate(LIST)
  a = b = 1;
// #pragma omp parallel private(a) shared(b)
#pragma omp parallel PRIVATE shared(b)
  a = b;
}

void expressions(int *values, int count) {
  int a = 1, b = 2;
// #pragma omp parallel num_threads(count + THREADS)
#pragma omp parallel num_threads(count + THREADS)
  ;
// #pragma omp parallel num_threads(count PLUS THREADS)
#pragma omp parallel num_threads(count PLUS THREADS)
  ;
// #pragma omp parallel num_threads(OUTER) if(count > THREADS)
#pragma omp parallel num_threads(OUTER) if (count > THREADS)
  ;
// #pragma omp parallel for schedule(static , THREADS)
#pragma omp parallel for schedule(static, THREADS)
  for (int i = 0; i < count; ++i)
    values[i] = i;
// #pragma omp target map(tofrom : SECTION) map(to : ONE,b)
#pragma omp target map(tofrom : SECTION) map(to : ONE, b)
  values[0] = a + b;
// #pragma omp target map(from : values[0 : THREADS])
#pragma omp target map(from : values[0 : THREADS])
  values[0] = a;
// #pragma omp task depend(in : LIST) depend(out : SECTION) priority(THREADS)
#pragma omp task depend(in : LIST) depend(out : SECTION) priority(THREADS)
  ;
}
