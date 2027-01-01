// Several headers have the same name, and the directories of the search path or
// of the including files tell which one is meant.  p3c writes the third and the
// last one, because their code changes, and copies the others.
#include <rex_equal_first.h>
#include <rex_equal_second.h>
#include <rex_equal_third.h>
#include <cstdio>

int main() {
  // The third part returns 1.  The test changes the value to 2.
  const int sum = first() * 1000 + second() * 100 + third() * 10 + last();
  std::printf("%d\n", sum);
  return sum == 3722 ? 0 : 1;
}
