int state = 1;

int init() { return state; }

int main() {
  static thread_local int own = init();
  state = 2;
  int sum = 0;
#pragma omp parallel num_threads(1) reduction(+ : sum)
  sum += own;
  return sum - 1;
}
