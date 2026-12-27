struct counter {
  int value;
  void add(int x) {
#pragma omp target
    value += x;
  }
};

int main() {
  counter c = {1};
  c.add(2);
  return c.value;
}
