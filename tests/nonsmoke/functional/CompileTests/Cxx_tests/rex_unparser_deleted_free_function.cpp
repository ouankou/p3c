// A deleted non-member function keeps its `= delete` definition.
void accept(int) = delete;
void accept(double) {}

int main() {
  accept(1.0);
  return 0;
}
