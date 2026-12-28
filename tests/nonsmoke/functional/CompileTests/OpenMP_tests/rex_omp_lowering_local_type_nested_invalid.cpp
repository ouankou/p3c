int run(int n) {
  struct worker {
    int value;
    int sum() {
      struct step {
        int size;
      } next = {2};
      int total = 0;
#pragma omp parallel reduction(+ : total)
      total += value * next.size;
      return total;
    }
  } object = {n};
  return object.sum();
}
