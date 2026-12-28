// Declarations of all kinds behind `case`, `default` and named labels: in
// functions, function templates and members of class templates.

namespace numbers {
int seven = 7;
inline int eight() { return 8; }
struct pair {
  int first;
  int second;
};
} // namespace numbers

int declaredBehindLabel(int value) { return value + 1; }

int inFunction(int kind) {
  int result = 0;
  switch (kind) {
  case 0:
    using number = int;
    result = number(1);
    break;
  case 1:
    typedef long wide;
    result = static_cast<int>(wide(2));
    break;
  case 2:
    struct point {
      int x, y;
    };
    result = point{1, 2}.y + 1;
    break;
  case 3:
    enum color { red = 4, green };
    result = red;
    break;
  case 4:
    using namespace numbers;
    result = seven - 2;
    break;
  case 5:
    // clang-format off
    namespace same = numbers;
    // clang-format on
    result = same::seven - 1;
    break;
  case 6:
    using numbers::eight;
    result = eight() - 1;
    break;
  case 7:
    static_assert(sizeof(int) >= 2, "size of int");
    result = 8;
    break;
  case 8:
    int declaredBehindLabel(int);
    result = declaredBehindLabel(8);
    break;
  case 9:
    int first, second;
    first = 4;
    second = 6;
    result = first + second;
    break;
  case 10:
  case 11: // two labels
    struct {
      int value;
    } unnamed;
    unnamed.value = kind;
    result = unnamed.value + 1;
    break;
  default:
    enum class state : char { off, on };
    result = state::on == state::off ? 0 : 100;
  }
  if (kind < 100)
    goto end;
  result = 0;
end:
  using total = int;
  return total(result);
}

template <typename T> T inTemplate(int kind) {
  T result = 0;
  switch (kind) {
  case 0:
    using number = T;
    result = number(1);
    break;
  case 1:
    typedef T same;
    result = same(2);
    break;
  case 2:
    struct point {
      T x, y;
    };
    result = point{1, 2}.y + 1;
    break;
  case 3:
    enum color { red = 4, green };
    result = red;
    break;
  case 4:
    using namespace numbers;
    result = seven - 2;
    break;
  case 5:
    // clang-format off
    namespace same_numbers = numbers;
    // clang-format on
    result = same_numbers::seven - 1;
    break;
  case 6:
    using numbers::eight;
    result = eight() - 1;
    break;
  case 7:
    static_assert(sizeof(T) >= 2, "size of T");
    result = 8;
    break;
  case 8:
    int declaredBehindLabel(int);
    result = declaredBehindLabel(8);
    break;
  case 9:
    T first, second;
    first = 4;
    second = 6;
    result = first + second;
    break;
  case 10:
  case 11:
    using numbers::pair;
    result = pair{kind, 1}.first + 1;
    break;
  default:
    T value;
    value = 100;
    result = value;
  }
  goto end;
end:
  using total = T;
  return total(result);
}

template <typename T> struct counter {
  T start;
  T count(int kind) {
    switch (kind) {
    default:
      using number = T;
      return start + number(kind);
    case 1:
      struct step {
        T width;
      };
      return start + step{T(1)}.width;
    }
  }
  T next() {
    goto again;
  again:
    T result = start + 1;
    return result;
  }
};

// Labels that are the whole body of a control statement; their declarations
// have a scope of their own.
struct item {
  static int count;
  item(int amount) { count += amount; }
};
int item::count = 0;

static int withoutBlock(int x) {
  item::count = 0;
  switch (x)
  case 0:
    typedef int integer;
  switch (x)
  case 1:
    item one(1);
  switch (x)
  case 2:
  default:
    using number = int;
  if (x > 3)
  first:
    item second(10);
  else
  other:
    item third(100), fourth(1000);
  while (x-- > 4)
  last:
    item fifth(10000);
  for (int i = 0; i < 2; ++i)
  again:
  once_more:
    struct step {
      int width;
    } local = {i};
  return item::count;
}

template <typename T> static int withoutBlockIn(T x) {
  item::count = 0;
  switch (x)
  case 0:
    using type = T;
  switch (x)
  case 1:
    item one(1);
  if (x)
  first:
    item second = item(x + 1);
  return item::count;
}

int main() {
  int failures = 0;
  for (int kind = 0; kind < 12; ++kind) {
    const int expected = kind == 10 ? 11 : kind + 1;
    failures += inFunction(kind) != expected;
    failures += inTemplate<int>(kind) != expected;
    failures += inTemplate<long>(kind) != expected;
  }
  failures += inFunction(12) != 100 || inTemplate<int>(12) != 100;
  counter<int> counted = {5};
  failures += counted.count(1) != 6 || counted.count(3) != 8;
  failures += counted.next() != 6;
  failures += withoutBlock(1) != 1101 || withoutBlock(6) != 20010;
  failures += withoutBlockIn(1) != 3 || withoutBlockIn(2L) != 3;
  failures += withoutBlockIn(0) != 0;
  return failures;
}
