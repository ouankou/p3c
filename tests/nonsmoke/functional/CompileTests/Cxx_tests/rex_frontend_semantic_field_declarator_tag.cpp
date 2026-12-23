// The tags first declared in the declarators of a header class's fields are
// declarations of the global scope.  The header class is not printed, so the
// fields' declarators are no place to print them; they are semantic, as the
// class is.
#include "rex_frontend_semantic_field_declarator_tag.hpp"

int main() {
  rex_sfdt_holder holder;
  holder.rex_sfdt_status = 0;
  holder.rex_sfdt_read = 0;
  holder.rex_sfdt_pointer = 0;
  return holder.rex_sfdt_pointer != 0;
}
