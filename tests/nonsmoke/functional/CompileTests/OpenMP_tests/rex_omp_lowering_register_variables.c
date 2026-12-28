// Variables with the storage class register, whose addresses C code can't take
#include <stdio.h>

static int run(register int step) {
  register int shared = 1, first = 2, last = 0, sum = 0, own;
  register double *values;
  double data[4] = {1, 2, 3, 4};
  values = data;
#pragma omp parallel num_threads(2) firstprivate(first) private(own)           \
    reduction(+ : sum)
  {
    register int local = first;
    own = local + step;
#pragma omp atomic
    shared += own;
    sum += own + (int)values[1];
#pragma omp task firstprivate(local) shared(shared)
    {
#pragma omp atomic
      shared += local;
    }
  }
  register int i;
#pragma omp parallel for lastprivate(last) num_threads(2)
  for (i = 0; i < 4; ++i)
    last = i + step;
#pragma omp parallel for num_threads(2) collapse(2)
  for (register int j = 0; j < 2; ++j)
    for (register int k = 0; k < 2; ++k)
#pragma omp atomic
      shared += j * k;
#pragma omp parallel num_threads(2) private(own)
  {
#pragma omp single copyprivate(own)
    own = 3;
#pragma omp atomic
    shared += own;
  }
  return shared * 1000 + last * 100 + sum;
}

int main(void) {
  printf("%d\n", run(2));
  int sum = 0;
#ifdef __x86_64__
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
    // The assembler code names the register.
    register int source __asm__("ecx") = 5;
    int copy;
    __asm__("movl %%ecx, %0" : "=r"(copy) : "r"(source));
    sum += copy;
  }
  // One declaration with a named register and a variable that the threads share
  register int fixed __asm__("r12") = 1, shared = 2;
#pragma omp parallel num_threads(2)
#pragma omp atomic
  shared += 3;
  sum += fixed + shared;
#endif
  printf("%d\n", sum);
  return 0;
}
