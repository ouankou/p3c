/* Macros whose expansion is more than one expression, or a part of one. */
#define UPDATABLE(a, b) &a, &b
#define ONE(x) (x)
#define ID(x) x
#define NEG(x) -x
#define BOTH(a, b) ID(a), ID(b)
#define ARGS(...) __VA_ARGS__
#define CALLS(function, x) function(x), function(x + 1)
#define PAIR 1, 2
#define ITEMS(ITEM) ITEM(one) ITEM(two)
#define TEXT(name) #name,
#define TEXTS(name) #name, #name "s"
#define ROWS(x) {x, x + 1}, {x + 2, x + 3}
#define JOIN(a, b) a##b
#define FIELDS(name, value) .name = value, .JOIN(name, 2) = value + 1
#define START(x) x = 1, x##2 = 2
#define CASES(x)                                                               \
  case x:                                                                      \
  case x + 1

struct Point {
  int a, a2;
};

static const char *names[] = {ITEMS(TEXT) "last"};
static const char *texts[] = {TEXTS(alpha), "beta", TEXTS(gamma)};
static int pairs[] = {PAIR, 3, PAIR};
static int rows[][2] = {ROWS(1), {9, 9}, ROWS(5)};

static int add(int *a, int *b, int c) { return *a + *b + c; }
static int two(int first, int second) { return first * 10 + second; }
static int next(int value) { return value + 1; }

static int select(int value) {
  switch (value) {
    CASES(3) : return 1;
    CASES(7) : return 2;
  }
  return 0;
}

int main(void) {
  int failures = 0;
  int x = 1, START(k), y = 2;
  struct Point p = {FIELDS(a, 5)};
  struct Point q = {FIELDS(a, ID(6) + ID(1))};

  failures += add(UPDATABLE(x, y), ONE(3)) != 6;
  failures += two(BOTH(k, k2)) != 12 || two(ARGS(x, y)) != 12;
  failures += two(CALLS(next, 3)) != 45 || two(ID(BOTH(ID(1), NEG(2)))) != 8;

  failures += sizeof(names) / sizeof(names[0]) != 3 || names[1][0] != 't';
  failures += sizeof(texts) / sizeof(texts[0]) != 5 || texts[4][5] != 's';
  failures += sizeof(pairs) / sizeof(pairs[0]) != 5 || pairs[4] != 2;
  failures += rows[1][0] != 3 || rows[4][1] != 8;
  failures += p.a2 != 6 || q.a2 != 8;
  failures += select(4) != 1 || select(7) != 2 || select(9) != 0;

  for (START(k); k < 4; ARGS(k++, k2++))
    ;
  failures += k != 4 || k2 != 5;
  return failures;
}
