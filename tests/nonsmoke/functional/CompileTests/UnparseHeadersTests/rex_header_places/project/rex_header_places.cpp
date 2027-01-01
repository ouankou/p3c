// Include directives reach headers in the folder of the source file, in the
// search path and outside of both.  p3c writes the headers whose code changes,
// and copies the others, also those that lead to a changed one.
#include "rex_places_copied.h"
#include <cstdio>
#include <rex_places_second.h>

int main() {
  // value() and outside() return 1.  The test changes the values to 2.
  const int sum = copied() * 100 + second();
  std::printf("%d\n", sum);
  return sum == 2042 ? 0 : 1;
}
