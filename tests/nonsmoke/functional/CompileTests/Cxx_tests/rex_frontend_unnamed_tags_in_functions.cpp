// Unnamed enums and unions in functions, templates and lambdas. The members of
// a union are names of the block that declares it.
int nested(int a) {
  union { int x; char y; };
  x = a;
  {
    union { int x; long z; };
    z = 0;
    x = 5;
    a += x;
  }
  return x + a;
}

template <typename T> T enums(T a) {
  enum { X, Y = sizeof(T) };
  {
    enum { Z = Y + 1 };
    a += Z;
  }
  return a + Y;
}

template <typename T> T unions(T a) {
  union { T x; char y; };
  x = a;
  {
    union { T x; long z; };
    z = 0;
    x = 5;
    a += x;
  }
  return x + a;
}

template <typename T> struct box {
  T value;
  template <typename U> int get(U u) {
    enum : short { K = 3 };
    static union { T first; U other; };
    other = u;
    auto add = [&](int more) {
      union { int m; int n; };
      m = more;
      return value + n + 2;
    };
    return add(other) + K;
  }
  static int count() {
    enum { N = sizeof(T) * 2 };
    return N;
  }
};

struct members {
  union { int x; char y; };
  int sum() {
    union { int x; };
    x = 2;
    return x + this->x;
  }
};

static union { int global; char unused; };

int statements() {
  int result = 0;
  global = 4;
  for (int i = 0; i < 2; i++) {
    union { int global; };
    global = i;
    result += global;
  }
  auto lambda = [&] {
    union { int global; };
    global = 10;
    {
      union { int global; };
      global = 20;
      result += global;
    }
    return global;
  };
  return lambda() + result + global;
}

int main() {
  if (nested(1) != 7)
    return 1;
  if (enums(1) != 10 || enums(2L) != 19)
    return 2;
  if (unions(1) != 7)
    return 3;
  box<char> b = {1};
  if (b.get(4) != 10 || box<int>::count() != 8)
    return 4;
  members m;
  m.x = 1;
  if (m.sum() != 3)
    return 5;
  return statements() == 35 ? 0 : 6;
}
