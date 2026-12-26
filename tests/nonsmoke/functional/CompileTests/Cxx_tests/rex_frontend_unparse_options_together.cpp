// The input has a header of its own and one of the system. Only the first is
// written.
#include "rex_frontend_unparse_options_together.h"
#include <stdlib.h>

int NS::half(int   value) { return value / 2; }

int main() {
  derived object;
  object.size = NS::half(8);
  object.member = checked(1L) + checked(10);
  unit other = {nested(3)};
  return abs(object.size + object.member + other.size - 22);
}
