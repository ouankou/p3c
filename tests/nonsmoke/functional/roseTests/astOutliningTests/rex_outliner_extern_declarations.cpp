// Variables and functions that blocks declare, in C++: in namespaces and
// members, and with overloads that the block hides
struct Item {
  int size;
  explicit Item(int n) : size(n) {}
  int next() { return ++size; }
};

int count = 100;

namespace lib {
int count = 3;
int values[] = {1, 2, 3};

// Belongs to the namespace
int run(int n) {
  int sum = 0;
#pragma rose_outline
  {
    extern int count, values[];
    count += n;
    values[0] = count;
    sum = values[0] + values[2];
  }
  return sum + count;
}
} // namespace lib

static int half(int n) { return n / 2; }

// Arrays as a whole, declared in front of the region
static int whole(int n) {
  extern int table[3];
  extern int (*function)(int count);
  int sum = n;
#pragma rose_outline
  {
    int (*pointer)[3] = &table;
    sum += (*pointer)[1] + sizeof(table) / sizeof(table[0]) + function(n);
  }
  return sum;
}

// Calls the function with a double.  The block hides the others.
static int convert(int n) {
  int sum = half(n);
#pragma rose_outline
  {
    int half(double);
    sum += half(n);
  }
  return sum;
}

class Counter {
  int step;

public:
  explicit Counter(int n) : step(n) {}
  int advance(int times) {
    int sum = 0;
#pragma rose_outline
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
#pragma rose_outline
  {
    extern int (&alias)[2];
    result += last + alias[1] + half(n);
  }
  return result;
}

// Typedefs of the function name the types
static int named(int n) {
  using Number = int;
  typedef Number Call(Number);
  extern const Number limit;
  int sum = limit;
#pragma rose_outline
  {
    extern Call *function;
    Number next(const Number &);
    sum += function(n) + next(n);
  }
  return sum;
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
int next(const int &n) { return n + 1; }

int main() {
  if (lib::run(2) != 5 + 3 + 5 || count != 100)
    return 1;
  if (convert(3) != 1 + 15)
    return 2;
  if (Counter(3).advance(5) != 11 + 8)
    return 3;
  if (apply(4) != 4 + 11 + 5 + 2)
    return 4;
  if (named(4) != 10 + 2 + 5)
    return 5;
  return whole(4) == 4 + 8 + 3 + 2 ? 0 : 6;
}
