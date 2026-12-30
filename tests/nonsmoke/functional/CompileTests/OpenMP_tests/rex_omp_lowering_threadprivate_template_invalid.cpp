template <int N> int run() {
  static int own = N;
#pragma omp threadprivate(own)
  int sum = 0;
#pragma omp parallel reduction(+ : sum)
  sum += own;
  return sum;
}

int main() { return run<0>(); }
