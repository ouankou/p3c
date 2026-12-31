// The bodies of lambdas get some of their statements from other files.
#include <cstdio>

template <typename F> static int call(F function, int argument) {
  return function(argument);
}

// An argument, also with a lambda in a lambda
struct Counter {
  int total = 0;
  int run(int limit) {
    call(
        [this, limit](auto start) {
          total += start;
#include "sum.inc"
          return call(
              [&](int factor) {
                if (factor > 1) {
#include "sum.inc"
                }
                return 0;
              },
              start + 1);
        },
        1);
    return total;
  }
};

int main() {
  const int counted = Counter().run(3);

  // A lambda in the other file
  int total = 0;
#include "call.inc"

  std::printf("%d %d\n", counted, total);
  return counted == 7 && total == 10 ? 0 : 1;
}
