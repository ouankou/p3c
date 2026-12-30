/* The directive comes from another file than its statement. The nodes of both
   would belong to different files, so the output would lack the statement. */
int main(void) {
  int x = 1;
#include "rex_openmp_included_directive.h"
  x++;
  return x - 2;
}
