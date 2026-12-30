// The outlined function can't name the variable in the template argument.
template <const int &V> int read() { return V; }

int main() {
  static const int n = 2;
  int sum = 0;
#pragma omp parallel reduction(+ : sum) num_threads(1)
  sum += read<n>();
  return sum - n;
}
