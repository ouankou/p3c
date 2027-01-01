// Directives stay in their places when the inliner replaces, moves and removes
// the statements that they stand next to.

static int twice(int n) { return 2 * n; }

static void add(int &sum) { sum += 5; }

static int conditional(int n) {
  int result = n;
#ifdef REX_UNKNOWN
  result += 100;
#else
  if (n > 9)
    return 9;
#endif
  result += 3;
#ifndef REX_UNKNOWN
  return result;
#endif
}

// The call is a statement.
static int asStatement() {
  int sum = 1;
  add(sum);
#ifdef REX_UNKNOWN
  sum += 100;
#else
  add(sum);
#endif
  add(sum);
#ifndef REX_UNKNOWN
  sum += 1;
#endif
  return sum;
}

// The variable is declared where it gets its value.
static int withLaterValue(int n) {
#ifdef REX_UNKNOWN
  n += 100;
#else
  int value;
#endif
  int other;
#ifndef REX_UNKNOWN
  value = twice(n);
  other = value;
#endif
  return value + other;
}

// The jump and the label are removed.
static int withJump(int n) {
  int sum = twice(n);
#ifndef REX_UNKNOWN
  goto next;
#endif
#ifndef REX_UNKNOWN
next:
#endif
  sum += twice(n);
  return sum;
}

// A label belongs to one statement.
static int behindLabels(int n) {
  int sum = 0, round = 0;
again:
#ifndef REX_UNKNOWN
  sum += twice(n) + twice(1);
#endif
  if (++round < 3)
    goto again;
  switch (n) {
  case 1:
#ifdef REX_UNKNOWN
    sum += 100;
#else
    int value = twice(n), other = value;
#endif
    sum += value + other;
    break;
  }
  switch (n) {
  default:
#ifndef REX_UNKNOWN
    int last = twice(sum);
#endif
    sum += last;
  }
  return sum;
}

// The loop moves into a block.
static int inLoop(int n) {
  int sum = 0;
#ifndef REX_UNKNOWN
  for (int i = twice(0), end = twice(n); i < end; ++i)
#ifdef REX_UNKNOWN
    sum += 100;
#else
    sum += i;
#endif
#endif
  return sum;
}

// The statements of the called function are copied.
static int inCalledFunction(int n) {
  int sum = conditional(n);
  sum += conditional(conditional(n + 8));
  return sum;
}

int main() {
  int failures = 0;
  failures += asStatement() != 17;
  failures += withLaterValue(3) != 12;
  failures += withJump(4) != 16;
  failures += behindLabels(1) != 48 || behindLabels(2) != 54;
  failures += inLoop(3) != 15;
  failures += inCalledFunction(2) != 17;
  return failures;
}
