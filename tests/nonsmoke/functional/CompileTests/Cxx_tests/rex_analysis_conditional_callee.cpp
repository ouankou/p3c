// A conditional expression can select the function a call calls, from two
// functions or two function pointers.

static int rex_one() { return 1; }
static int rex_two() { return 2; }

int main(int argc, char **) {
  int (*rex_pointer)() = rex_one;
  return (argc > 1 ? rex_one : rex_two)() +
         (argc > 1 ? rex_pointer : &rex_two)() - 3;
}
