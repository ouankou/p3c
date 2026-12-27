// Outside of the function, `Box` is the parameter of another template.
template <class T> struct Value {
  T value;
};

template <template <class> class Box> int sum(int value) {
  int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  {
    Box<int> box = {value};
    result += box.value;
  }
  return result;
}
int main() { return sum<Value>(5); }
