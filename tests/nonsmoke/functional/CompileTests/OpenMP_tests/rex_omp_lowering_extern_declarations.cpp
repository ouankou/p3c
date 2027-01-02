// Variables and functions that blocks declare, in C++: in namespaces and
// members, and with overloads that the block hides
#include <cstdio>

struct Item {
  int size;
  explicit Item(int n) : size(n) {}
  int next() { return ++size; }
};

int count = 100;

namespace lib {
int count = 3;
static int values[] = {1, 2, 3};

// Belongs to the namespace
int run(int n) {
  int sum = 0;
#pragma omp parallel for reduction(+ : sum) num_threads(2)
  for (int i = 0; i < 4; i++) {
    extern int count, values[];
#pragma omp atomic
    count += n;
    sum += values[i % 3];
  }
  return sum + count;
}
} // namespace lib

static int half(int n) { return n / 2; }

// Calls the function with a double.  The block hides the others.
static int convert(int n) {
  int sum = 0;
#pragma omp parallel for reduction(+ : sum) num_threads(2)
  for (int i = 0; i < 3; i++) {
    int half(double);
    sum += half(n + i);
  }
  return sum + half(n);
}

// Arrays as a whole, declared in front of the region
static int whole(int n) {
  extern int table[3];
  extern int (*function)(int count);
  int sum = n;
#pragma omp parallel for reduction(+ : sum) num_threads(2)
  for (int i = 0; i < 3; i++) {
    int (*pointer)[3] = &table;
    sum += (*pointer)[i] + sizeof(table) / sizeof(table[0]) + function(i);
  }
  return sum;
}

class Counter {
  int step;

public:
  explicit Counter(int n) : step(n) {}
  int advance(int times) {
    int sum = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(sum)
    {
      extern int last;
      extern Item object;
      extern const int limit;
      for (int i = 0; i < times && last < limit; i++)
        last += step;
      sum = last + object.next();
    }
    return sum;
  }
};

template <typename T> T apply(T n) {
  extern int last;
  T result = n;
#pragma omp parallel for reduction(+ : result) num_threads(2)
  for (int i = 0; i < 2; i++) {
    extern int (&alias)[2];
    result += last + alias[i] + half(n);
  }
  return result;
}

int last = 2;
Item object(7);
extern const int limit;
const int limit = 10;
static int pair[2] = {4, 5};
int table[3] = {7, 8, 9};
int (&alias)[2] = pair;
int half(double n) { return (int)(n * 10) / 2; }
int (*function)(int) = half;

int main() {
  printf("%d %d\n", lib::run(2), count);
  printf("%d\n", convert(3));
  printf("%d\n", Counter(3).advance(5));
  printf("%d\n", apply(4));
  printf("%d\n", whole(4));
  return 0;
}
