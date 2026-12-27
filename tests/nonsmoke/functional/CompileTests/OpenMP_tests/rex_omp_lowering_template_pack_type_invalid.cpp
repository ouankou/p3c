// The type of `Used` depends on the pack, so it can't come ahead of the pack.
#include <type_traits>

template <class... Ts, std::enable_if_t<(sizeof...(Ts) > 0), int> Used = 7>
int count(int value) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
  {
#pragma omp single
    result = value + Used;
  }
  return result;
}
int main() { return count<int, char>(5); }
