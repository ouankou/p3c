#include <rex_library.h>

#include "rex_library_changed.h"
#include "rex_library_types.h"

int main() {
  return rex_changed_value() + rex_library_value() + rex_own_value() == 432 ? 0
                                                                            : 1;
}
