/* The comma in front of 7 can be in both files. */
int system_comma(void) {
  const int list[] = {
#include "rex_outliner_included_list.inc"
#include <rex_outliner_system_comma.inc>
  };
  int total = 0;
#pragma rose_outline
  {
    total += list[0];
  }
  return total;
}
