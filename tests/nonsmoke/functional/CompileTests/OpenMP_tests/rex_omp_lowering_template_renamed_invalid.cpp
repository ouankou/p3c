template <class T, int N> struct Host {};
template <class T, int N> struct Host<T *, N> {
  T x;
  T method();
};
template <class U, int M> U Host<U *, M>::method() {
  U result = 0;
#pragma omp parallel num_threads(1) shared(result)
  result = x + M;
  return result;
}
int main() { return Host<int *, 0>{0}.method(); }
