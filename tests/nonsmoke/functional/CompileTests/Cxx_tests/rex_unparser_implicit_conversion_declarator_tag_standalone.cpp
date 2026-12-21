// An implicit conversion to a type that names a header declarator tag writes
// no type, so the tag needs no visible declaration at the conversion.

#include "rex_unparser_implicit_conversion_declarator_tag.h"

int main() {
  rex_holder holder;
  holder.callback = 0;
  return holder.callback != 0;
}
