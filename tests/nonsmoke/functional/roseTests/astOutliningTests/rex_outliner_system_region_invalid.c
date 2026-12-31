/* A region can't take over what it needs from a system header. */
int system_region(int total) {
#pragma rose_outline
  {
#include "rex_outliner_system_region.inc"
  }
  return total;
}
