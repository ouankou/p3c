// Outlined blocks use constants of the functions around them where only a
// constant is allowed.

template <int N> struct Holder {
  int values[N];
};
template <int N> int get() { return N * 10; }

int places(int sum) {
  const int n = 2;
  constexpr long m = n + 1;
#pragma rose_outline
  {
    int values[n] = {1, 2};
    Holder<m> holder = {{5}};
    switch (sum) {
    case n - 1:
      sum += 100;
      break;
    case m:
      sum += 200;
    }
    sum += values[n - 1] + holder.values[0] + get<n>() * n;
  }
  return sum;
}

template <int M> int instance(int sum) {
  const int n = M * 2;
#pragma rose_outline
  {
    int values[n];
    values[n - 1] = 3;
    Holder<n + 1> holder = {{4}};
    sum += values[n - 1] + holder.values[0] + (int)sizeof values;
  }
  return sum;
}

int main() {
  return places(1) == 148 && instance<2>(1) == 24 && instance<3>(1) == 32 ? 0
                                                                          : 1;
}
