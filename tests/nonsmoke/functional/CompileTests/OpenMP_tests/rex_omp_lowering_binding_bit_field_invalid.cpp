struct flags {
  int first : 4, second : 4;
};
int main() {
  flags object = {3, 4};
  auto [x, y] = object;
  int s = 0;
#pragma omp parallel num_threads(1)
  s = x * y;
  return s - 12;
}
