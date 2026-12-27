// A region can't use a function parameter pack of the function around it.
template <class... Ts> int sum(Ts... values) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result)
#pragma omp single
  {
    int list[] = {values...};
    result = list[0];
  }
  return result;
}
int main() { return sum(1, 2, 3); }
