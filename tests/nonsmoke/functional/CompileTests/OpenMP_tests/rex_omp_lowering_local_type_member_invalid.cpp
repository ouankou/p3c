struct box {
  int run(int x) {
    enum { two = 2 };
    int sum = 0;
#pragma omp parallel reduction(+ : sum)
    sum += x * two;
    return sum;
  }
};
