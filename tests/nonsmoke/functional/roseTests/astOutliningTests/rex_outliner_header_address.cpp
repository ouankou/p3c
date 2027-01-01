// The separate file gets other addresses from find_operation() than the source
// file. p3c reports that.

#include "rex_outliner_header_address.h"

int main() {
  int result = 0;
#pragma rose_outline
  {
    const operation found = find_operation();
    result = found.function(*found.limit);
  }
  return result == 5 ? 0 : 1;
}
