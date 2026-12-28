// The lambda has no address of the constant that it could give the threads.
int main() {
  const int limit = 3;
  auto count = [](int n) {
    int sum = 0;
#pragma omp parallel reduction(+ : sum)
    sum += limit + n;
    return sum;
  };
  return count(1) == 0;
}
