template <class... Ts> struct List {};
template <class... Ts, class... Us> int count(List<Ts...>, List<Us...>) {
  int result = 0;
#pragma omp parallel num_threads(1) shared(result)
  result = sizeof...(Ts) + sizeof...(Us);
  return result;
}
int main() { return count(List<int>(), List<int, long>()); }
