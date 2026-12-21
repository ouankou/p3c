// The header's template is instantiated here, so unparsing every node also
// prints the header's new-expressions.
#include "rex_frontend_new_expression_written_elaboration.h"

void rex_new_use() {
  int value = 0;
  rex_new_owner<0> owner(&value, 0);
}
