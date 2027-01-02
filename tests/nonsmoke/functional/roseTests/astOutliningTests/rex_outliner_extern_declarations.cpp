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

// Default arguments only count in their block. Only blocks declare this
// function, because its definition has another name.
static int other_block(int n);
static int default_arguments(int n) {
  typedef int Number;
  int local = n;
  int sum = 0;
  int twice_as_much(Number = sizeof(local));
#pragma rose_outline
  {
    sum = twice_as_much(n) + twice_as_much() + other_block(n);
  }
  return sum;
}
static int other_block(int n) {
  int twice_as_much(int = 5);
  return twice_as_much(n) + twice_as_much();
}

// A declaration in one function doesn't change the meaning of calls in others
int overloaded(int n);
static int first_overload(int n) {
  int sum = 0;
#pragma rose_outline
  {
    int overloaded(double n) __attribute__((const));
    sum = overloaded(n + 0.5);
  }
  return sum;
}
static int other_overload(int n) {
  int sum = overloaded(n + 0.5);
  {
    int overloaded(double n);
    sum += overloaded(n + 0.5) * 100;
  }
  return sum + overloaded(n + 0.5) * 10000;
}
int overloaded(int n) { return n; }
int overloaded(double n) { return (int)(n * 4); }

// A friend declaration isn't a member, and doesn't make the name visible.
int befriended(double n) { return (int)(n * 4); }
static int first_friend(int n) {
#pragma rose_outline
  {
    int befriended(int n);
    n = befriended(n);
  }
  return n;
}
class Secret {
  friend int befriended(int n);
  static int value;
};
int Secret::value = 9;
static int other_friend(int n) { return befriended(n); }
int befriended(int n) { return n + Secret::value; }

int defined(int n) __asm__("_Z13twice_as_muchi");
int defined(int n) { return 2 * n; }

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
  if (default_arguments(4) != 8 + 2 * (int)sizeof(int) + 8 + 10)
    return 6;
  if (first_overload(3) != 14 || other_overload(3) != 31403)
    return 7;
  if (first_friend(1) != 10 || other_friend(1) != 4 || befriended(1) != 10)
    return 8;
  return whole(4) == 4 + 8 + 3 + 2 ? 0 : 9;
}
