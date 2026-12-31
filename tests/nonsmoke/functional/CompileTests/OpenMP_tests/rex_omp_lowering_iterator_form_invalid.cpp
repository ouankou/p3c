#include <vector>

int main() {
  std::vector<int> values(9, 1);
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (std::vector<int>::iterator it(values.begin()); it != values.end(); ++it)
    sum += *it;
  return sum;
}
