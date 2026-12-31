// A separate file would have another object `calls`: both files include it.
#include "rex_outliner_header_static.h"

int main(void) {
#pragma rose_outline
  {
    calls++;
  }
  return calls - 1;
}
