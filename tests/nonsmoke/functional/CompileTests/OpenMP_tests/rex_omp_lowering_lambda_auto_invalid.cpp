// Outside of the lambda, the type of `n` has no name.
int main() {
  auto count = [](auto n) {
    int sum = 0;
#pragma omp parallel reduction(+ : sum)
    sum += n;
    return sum;
  };
  return count(1) == 0;
}
