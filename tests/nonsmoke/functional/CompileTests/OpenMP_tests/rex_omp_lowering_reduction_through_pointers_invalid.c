void add(int **p, int n) {
#pragma omp parallel reduction(+ : p[1][0:n])
  p[1][0] += 1;
}
