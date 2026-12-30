// An outlined block uses constants of the function around it where only a
// constant is allowed.  A const variable is none in C.

int main(int argc, char **argv) {
  constexpr int n = 3, wide = n + 1;
  const int plain = 4;
  int sum = argc;
#pragma rose_outline
  {
    int values[n] = {1, 2, 3}, others[wide * 2] = {};
    static_assert(n == 3);
    switch (sum) {
    case n - 2:
      sum += values[n - 1];
      break;
    case wide:
      sum += 100;
    }
    sum += plain + (int)sizeof values + (int)sizeof others;
  }
  return sum == 52 ? 0 : 1;
}
