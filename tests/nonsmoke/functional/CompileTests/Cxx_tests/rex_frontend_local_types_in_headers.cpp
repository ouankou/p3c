#include "rex_frontend_local_types_in_headers.hpp"

const child::later child::table[] = {1, 2};

int main() {
  child object;
  dependent<int> pattern;
  if (object.use_later_types(1) != 5 || object.use_inherited_type(1) != 5 ||
      object.use_instantiations(1) != 16 || object.use_types_of_parent(1) != 21)
    return 1;
  if (pattern.use_local_types(1) != 4 || names::use_types(1) != 6 ||
      use_other_names(1) != 8)
    return 2;
  return 0;
}
