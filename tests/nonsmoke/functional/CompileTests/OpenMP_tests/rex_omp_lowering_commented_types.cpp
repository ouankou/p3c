// Local classes with comments and directives in front of them. The classes
// leave their functions, because outlined code uses them.
#include <cstdio>
#include <vector>

static int classes(int n) {
  // The first statement
  class counter {
  public:
    explicit counter(int start) : value(start) {}
    // Inside of the class
    int next() { return ++value; }

  private:
    int value;
  };
#define START 4
  // The next one
  using counters = std::vector<counter>;
  counters all(n, counter(START));
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < n; ++i)
    sum += all[i].next();
  return sum;
}

struct holder {
  int factor;
  int run(int n) {
    /* The first statement of a member function */
    struct item {
      int value;
    };
    int sum = 0;
    for (int k = 0; k < 2; ++k) {
      // The first statement of a loop
      enum class kind { odd, even };
#pragma omp parallel for reduction(+ : sum)
      for (int i = 0; i < n; ++i) {
        item one{i * factor};
        const kind which = i % 2 == 0 ? kind::even : kind::odd;
        sum += which == kind::even ? one.value : 1;
      }
    }
    return sum;
  }
};

// A type that uses the values of another one
static int values(int n) {
  // The kinds
  enum class kind { small = 3, large = 4 };
  // An object with a kind
  struct item {
    kind own = kind::large;
    int get() const { return own == kind::small ? 1 : int(kind::large); }
  };
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < n; ++i) {
    item one;
    sum += one.get() + (one.own == kind::large);
  }
  return sum;
}

int main() {
  std::printf("%d %d %d\n", classes(3), holder{5}.run(4), values(3));
  return 0;
}
