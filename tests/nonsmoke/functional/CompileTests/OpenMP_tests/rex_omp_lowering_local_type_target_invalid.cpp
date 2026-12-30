struct box {
  int run(int x) {
    struct pair {
      int a, b;
    };
    int sum = 0;
#pragma omp target map(tofrom : sum)
    {
      pair local = {x, 1};
      sum = local.a + local.b;
    }
    return sum;
  }
};

int main() { return box().run(-1); }
