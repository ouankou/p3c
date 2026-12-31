// The bodies of lambdas get some of their statements from other files.
#include <cstdio>

static const int limit = 4;
static int total = 0;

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

// The initializers of a variable, a member and a parameter
static auto global = [] {
#include "sum.inc"
};

struct Holder {
  void (*member)() = [] {
#include "sum.inc"
  };
};

static int parameter(int value = [] {
#include "sum.inc"
  return total;
}()) {
  return value;
}

int main() {
  const int counted = Counter().run(3);

  auto local = [&](int start) {
#include "sum.inc"
    return start + total;
  };
  const int first = local(3);
  void (*several[])() = {[] {
#include "sum.inc"
                         },
                         [] {
                           total += 100;
#include "sum.inc"
                         }};
  for (auto *function : several)
    function();
  global();
  Holder().member();
  const int second = parameter();

  // A lambda in the other file
#include "call.inc"

  // A block that is an expression
  int block = ({
#include "sum.inc"
    total;
  });

  std::printf("%d %d %d %d %d\n", counted, first, second, total, block);
  return counted == 7 && first == 9 && second == 136 && total == 152 &&
                 block == 152
             ? 0
             : 1;
}
