template <typename T> void add(T *a, int n) {
#pragma omp target teams distribute parallel for map(tofrom : a[0 : n])
  for (int i = 0; i < n; i++)
    a[i] += 1;
}

int main() {
  int a[4] = {1, 2, 3, 4};
  add(a, 4);
  return a[0];
}
