// Headers that the output does not contain keep their names, so an
// `#include_next` in them finds the same file as before. Neither a header of
// the application nor a file next to this one hides a system header with the
// same name.
#include "rex_hidden.hpp"
#include <rex_hidden.hpp>
#include <rex_next.hpp>
#include <stdlib.h>

#include "rex_macro.hpp"
#define REX_SYSTEM_HEADER <rex_macro.hpp>
#include REX_SYSTEM_HEADER

int main() {
  return application_value() + system_value() + next_value() +
                     application_macro_value() + system_macro_value() +
                     abs(-1) ==
                 21
             ? 0
             : 1;
}
