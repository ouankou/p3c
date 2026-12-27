template <class T, int> struct Host {
  T x;
  T method() {
    T result = 0;
#pragma omp parallel num_threads(1) shared(result)
    result = x;
    return result;
  }
};
int main() { return Host<int, 1>{0}.method(); }
