struct Host {
  int x;
  int method() {
    int result = 0;
#pragma omp parallel num_threads(1) shared(result)
    {
      auto copy = [*this] { return x; };
      result = copy();
    }
    return result;
  }
};
int main() { return Host{0}.method(); }
