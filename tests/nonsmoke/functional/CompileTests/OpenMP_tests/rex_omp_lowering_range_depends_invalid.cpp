#include <vector>

int sum(const std::vector<std::vector<int>> &rows) {
  int result = 0;
#pragma omp parallel for collapse(2) reduction(+ : result)
  for (const auto &row : rows)
    for (int value : row)
      result += value;
  return result;
}
