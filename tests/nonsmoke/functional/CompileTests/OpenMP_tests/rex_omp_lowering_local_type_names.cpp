// Names that go through local types: members, enumerators, and types and
// functions that have local types among their template arguments.
#include <cstdio>
#include <vector>

template <typename T> static T function_template(T x) {
  enum { size = 4 + sizeof(T) / 8 };
  enum Color { red, green = 5 };
  enum class Kind : short { small = 1, large };
  struct Local {
    enum State { off, on = 3 };
    enum { depth = 2 };
    int value;
    static int twice(int x) { return 2 * x; }
    int add(int x) { return value + x; }
  };
  T values[size] = {};
  int sum = 0;
  Color color = red;
#pragma omp parallel for num_threads(2) reduction(+ : sum) firstprivate(color)
  for (int i = 0; i < size; i++) {
    int (*function)(int) = &Local::twice;
    int Local::*member = &Local::value;
    int (Local::*method)(int) = &Local::add;
    Local item = {i};
    Kind kind = i % 2 == 0 ? Kind::small : Kind::large;
    values[i] = x + i;
    color = i > 1 ? green : red;
    switch (color) {
    case red:
      sum += 1;
      break;
    case green:
      sum += 10;
      break;
    }
    sum += Local::twice(i) + function(i) + item.*member + (item.*method)(1) +
           static_cast<int>(kind) * 100 + Local::on + Local::depth;
  }
#pragma omp parallel num_threads(1)
#pragma omp single
#pragma omp task shared(sum)
  sum += size + Local::on * Local::twice(static_cast<int>(Kind::large));
  for (T value : values)
    sum += static_cast<int>(value);
  return static_cast<T>(sum);
}

template <int N> struct Buffer {
  int data[N];
  int size() const { return N; }
};
template <int N, typename T> T scale(T x) { return N * x; }
template <typename T> int width() { return sizeof(T); }

template <typename T> T arguments(T x) {
  enum { n = 3, m = sizeof(T) };
  struct Local {
    int a[2];
  };
  T s = 0;
  std::vector<Local> outside(3);
#pragma omp parallel num_threads(1)
  {
    Buffer<n> b;
    Buffer<m> c;
    std::vector<Buffer<m>> d(2);
    std::vector<Local> e = outside;
    Local last = {{1, 2}};
    e.push_back(last);
    typedef T Row[m];
    Row rows[2];
    s = x + b.size() + c.size() * 10 + d[0].size() * 100;
    s += scale<n>(x) + scale<m>(x) + width<Local>() + e.size() + e[3].a[1];
    s += sizeof(rows) / sizeof(T) * 1000;
  }
  return s;
}

template <typename T> struct Table {
  enum { count = 3 };
  enum { bytes = sizeof(T) + 1 };
  static const int length = 4;

  T sizes(T x) {
    T s = 0;
#pragma omp parallel num_threads(1)
    {
      T one[count], two[bytes], three[length * 2];
      Buffer<count> b;
      Buffer<bytes> c;
      s = x + sizeof(one) / sizeof(T) + sizeof(two) / sizeof(T) +
          sizeof(three) / sizeof(T) + b.size() * 100 + c.size() * 1000;
    }
    return s;
  }
};

class Outer {
  int secret = 4;

public:
  int member_function(int x) {
    enum { count = 3 };
    enum Mode { first, second };
    struct Pair {
      int a, b;
      static Pair make(int x) { return {x, x + 1}; }
    };
    int sum = 0;
#pragma omp parallel for reduction(+ : sum)
    for (int i = 0; i < count; i++) {
      int table[count] = {1, 2, 3};
      Mode mode = i == 0 ? first : second;
      sum += Pair::make(i).b + table[i] + (mode == second ? x : 0);
    }
    return sum;
  }

  int friends(int depth) {
    struct Local {
      static int get(Outer &outer) { return outer.secret; }
      int again(Outer &outer) { return outer.friends(0); }
    };
    int sum = 0;
    if (depth == 0)
      return 7;
#pragma omp parallel for reduction(+ : sum)
    for (int i = 0; i < 4; i++) {
      Local local;
      sum += Local::get(*this) + local.again(*this);
    }
    return sum;
  }
};

int main() {
  Outer outer;
  std::printf("%d %g %d %d\n", function_template(1), function_template(2.0),
              outer.member_function(7), outer.friends(1));
  std::printf("%d %g\n", arguments(1), arguments(2.0));
  std::printf("%d %g\n", Table<int>().sizes(1), Table<double>().sizes(2));
  return 0;
}
