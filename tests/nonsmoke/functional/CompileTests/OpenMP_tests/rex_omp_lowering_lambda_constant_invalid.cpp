// The lambda has no address of the constant that it could give the threads.
struct interval {
  int first, last;
};

int main() {
  constexpr interval limits = {3, 4};
  auto count = [](int n) {
    int sum = 0;
#pragma omp parallel reduction(+ : sum)
    sum += limits.last + n;
    return sum;
  };
  return count(1) == 0;
}
