/* The outlined function gets a file of its own, but uses the static variables
   and functions of this file. Both files have to use the same objects. */
static int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1

static int counter = 0;
static int next(int step) {
  static int calls = 0;
  counter += step;
  return ++calls;
}
static int twice(int x) { return 2 * x; }
inline int thrice(int x) { return 3 * x; }
extern int thrice(int x);
static const int table[] = {1, 2, 3};
typedef int (*function)(int);
static function chosen = twice;

int main(void) {
  int result = 0;
  const int *first = table;
  function same = twice;
#pragma rose_outline
  {
    CHECK(next(1) == 1);
    CHECK(next(5) == 2);
    result += twice(3) + thrice(4);
    counter += 100;
    CHECK(first == table && chosen == same && same == twice);
  }
  CHECK(result == 18 && next(1) == 3 && counter == 107);
  return errors;
}
