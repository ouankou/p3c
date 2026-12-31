#define TWICE(x) (2 * (x))
void compute(void) {
#pragma omp parallel num_threads(TWICE(1, 2))
  ;
}
