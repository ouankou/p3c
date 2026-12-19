// The text between a scope's last statement and the scope's end is emitted
// exactly once, whether the statement is replayed from its tokens or printed
// from the AST.  The translator renames each `*_rename_me` declaration, which
// makes the AST print it.
#include "rex_unparser_token_trailing_boundary.h"

namespace N {
int n_keep;
int n_rename_me;
  // namespace tail marker
}

namespace E {
  // empty namespace marker
}

void f() {
  int f_keep;
  int f_rename_me; // block same-line marker
}

int g_keep = h_keep;
int g_rename_me;
#if 0
int g_dead_marker;
#endif
     // file tail marker
