// A program can include a file more than once on purpose.
#include <stdio.h>

#define ENTRY(name, value) int name = value;
#include "rex_outliner_repeated_includes_list.def"

#define ENTRY(name, value) int twice_##name = 2 * value;
#include "rex_outliner_repeated_includes_list.def"

int main(void) {
  int sum = 0;
#pragma rose_outline
  {
    sum = red + green + twice_red + twice_green;
  }
  printf("%d\n", sum);
  return sum == 21 ? 0 : 1;
}
