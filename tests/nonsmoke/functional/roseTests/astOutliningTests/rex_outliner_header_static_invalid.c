// A separate file would have another object `calls`: both files include it. The
// source file can't pass the address of a thread-local object.
#include "rex_outliner_header_static.h"

int main(void) {
#pragma rose_outline
  {
    calls++;
  }
  return calls - 1;
}
