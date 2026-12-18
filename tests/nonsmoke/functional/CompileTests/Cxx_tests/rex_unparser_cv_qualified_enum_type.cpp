// A cv-qualified enum type spelled on its own names the enum, as GCC 16's
// `const _Search_mode _M_search_mode;` does; only a declaration that owns the
// enum's inline definition spells its body.  The enum here is declared in a
// header, so its enumerators have no source surface in this file.
#include "rex_unparser_cv_qualified_enum_type.hpp"

const rex_enum::Mode default_mode = rex_enum::Mode::depth;

int main() {
  const rex_enum::Executor<int> executor(default_mode == rex_enum::Mode::depth);
  return executor.go() == 1 ? 0 : 1;
}
