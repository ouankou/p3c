// A class in a header owns the types that its typedefs and aliases define, also
// when the header itself is not printed.
#include "rex_frontend_header_member_tags.h"

int main() {
  direct_alias a = {1};
  alias_kind kind = alias_first;
  pointer_alias pointer = &kind;
  members::alias c = {2};
  members::unnamed_union u;
  u.a = 3;
  integer_for<unsigned long>::kind number =
      (integer_for<unsigned long>::kind)(unsigned long)&a;
  return header_sum() == 64 && a.a + *pointer + c.c + u.a == 9 &&
                 local_sum() == 9 && ((direct_alias *)number)->a == 1
             ? 0
             : 1;
}
