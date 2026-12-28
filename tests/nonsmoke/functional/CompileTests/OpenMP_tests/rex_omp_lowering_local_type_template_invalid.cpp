template <typename T> T run(T x) {
  struct local {
    T value;
  } object = {x};
  T sum = 0;
#pragma omp parallel reduction(+ : sum)
  sum += object.value;
  return sum;
}

int main() { return run(0); }
