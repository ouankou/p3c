// Calls in declarations of several variables: the inlined statements stand
// between the declarations.
static int count = 0;

static int next(int x) {
  ++count;
  if (x > 100)
    return x;
  return x + 1;
}

static int twice(int x) { return 2 * x; }

struct counter {
  int value;
  int add(int x) {
    value += x;
    return value;
  }
};

static counter make(int x) {
  counter c = {x};
  return c;
}

static int inBlock() {
  int a = next(1), b = next(a), *p = &a, c = twice(*p) + b;
  return 100 * a + 10 * b + c;
}

static int inLoop() {
  int sum = 0;
  for (int i = next(0), n = next(i + 3); i < n; ++i)
    sum += i;
  for (int i = 0, n = twice(2); i < n; ++i)
    for (int j = i, m = next(i); j < m; ++j)
      sum += 10;
  return sum;
}

static int inBody(int x) {
  int result = 0;
  if (x > 0)
    for (int i = 0, n = twice(x); i < n; ++i)
      ++result;
  else
    for (int i = next(x), n = 5; i < n; ++i)
      result += 10;
  return result;
}

static int withObjects() {
  counter c = {1};
  int a = c.add(2), b = c.add(a);
  int d = make(3).add(1), e = make(a).add(b);
  return a * 1000 + b * 100 + d * 10 + e;
}

static int withOrder() {
  int x = 5, y = next(x), z = x = 7, w = next(x);
  return x * 1000 + y * 100 + z * 10 + w;
}

static int withTypes() {
  enum kind { one = 1, two } a = one, b = kind(next(0) + 1);
  struct {
    int value;
  } c = {next(2)}, d = {next(c.value)};
  int sum = 0;
  for (
      struct pair { int first, last; } p = {next(0), 3}, q = {next(1), 4};
      p.first < p.last; ++p.first)
    sum += q.first;
  return a * 1000 + b * 100 + c.value * 10 + d.value + sum;
}

// The type stays when the variable that is declared with it isn't used.
static int withUnusedVariable() {
  enum kind { one = 1, two } unused = one;
  kind used = kind(next(1));
  return used;
}

// A label belongs to one statement, and the block behind it isn't one of the
// source: the variables stay known after it.
static int behindLabels(int x) {
  int sum = 0;
  switch (x) {
  case 1:
  case 2:
    int a = next(x), b = twice(a);
    sum = 10 * a + b;
    break;
  }
  switch (x) {
  default:
    int c = twice(x), *p = &c;
    sum += *p;
  }
  switch (x) {
  case 2: {
    int d = next(1), e = twice(d);
    sum += d + e;
  }
  }
  // One variable leaves its label, too.
  int round = 0;
again:
  int f = next(round);
  sum += f;
  if (++round < 3)
    goto again;
  switch (x) {
  case 1:
  one:
    int g = twice(round);
    sum += g;
    if (++round < 5)
      goto one;
  }
  return sum;
}

int main() {
  int failures = 0;
  failures += inBlock() != 237;
  failures += count != 2;
  failures += inLoop() != 50;
  failures += count != 8;
  failures += inBody(2) != 4 || inBody(0) != 40;
  failures += withObjects() != 3649;
  failures += withOrder() != 7678;
  failures += withTypes() != 1238;
  failures += withUnusedVariable() != 2;
  failures += behindLabels(1) != 46 || behindLabels(2) != 52;
  return failures;
}
