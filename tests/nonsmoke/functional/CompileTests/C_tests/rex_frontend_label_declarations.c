/* Declarations behind labels, also as the only statement of a label. */

int declaredBehindLabel(int value) { return value + 1; }

static int select(int kind) {
  int result = 0;
  switch (kind) {
  case 0:
    typedef int number;
    number one = 1;
    result = one;
    break;
  case 1:
    struct point {
      int x, y;
    };
    struct point corner = {1, 2};
    result = corner.y;
    break;
  case 2:
    enum color { red = 3, green } shade;
    shade = red;
    result = shade;
    break;
  case 3:
    int declaredBehindLabel(int);
    result = declaredBehindLabel(3);
    break;
  case 4:
    _Static_assert(sizeof(int) >= 2, "size of int");
    result = 5;
    break;
  case 5:
  case 6: /* two labels */
    int first = 3, second = 3;
    result = first + second;
    break;
  default:
    static const int fallback = 100;
    result = fallback;
  }
  goto end;
end:
  extern int declaredBehindLabel(int);
  return declaredBehindLabel(result) - 1;
}

int main(void) {
  int failures = 0;
  for (int kind = 0; kind < 6; ++kind)
    failures += select(kind) != kind + 1;
  failures += select(7) != 100;
  return failures;
}
