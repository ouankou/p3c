// Only the changed statements are written again.  The translator renames each
// variable with the ending "rename_me", so the output must be this text with
// the new names.  The changed statements have the layout of the unparser.  The
// others have unusual spacing, which shows that their tokens are kept.
#include "rex_unparser_token_gaps.h"
#define ON 1

int comments() {
  int   before = 1; // before
  // in front
  int first_rename_me = before; /* behind */

  first_rename_me++; // behind the use
  before++;        // unchanged
  /* free */
  return   before;
}

int conditionals(int   n) {
  int   before = 1;
#if ON
  int second_rename_me = before; // in the active branch
#else
  int   other = before;
#endif
  /* in front */
  n   += before;
#if ON
  // comment
  return   n;
#endif
}

int g_before; // global
#if ON
int nested(int   n) {
  if (n){
    // first in the block
    int third_rename_me = n; // in the block
    // free
    return   n; // last in the block
  }
  // between the statements
  switch (n){
  case 1: // case
    n   ++;
    break;
  default:
    n   ++; { int fourth_rename_me = 3; /* a */ n   ++; /* b */ }
  }
  return   0;
  // end of the function
}
#endif
// between the functions
int   one_line() { return   0; } // behind the function
int g_rename_me; // global change
int   g_last; // last

// Declarations without a block
int declarations(int   n) {
  switch (n) {
  case 1: // case
    int   x; // in a case
    x   = 4;
    return   x;
  default:
    int   y = 3; // in the default case
    n   += y;
  }
again:
  int   one = 1; // behind a label
  n   += one;
  if (n < 5)
    goto   again;
  if (n < 0)
    int   two = 2; // in an if statement
  for (int   i = 0; i < 3; ++i)
    int   three = 3; // in a loop
  int fifth_rename_me = 2; // behind the loops
  return   n;
}

class members {
  int   first; // first
public:
  int m_rename_me; // changed
  int   last; // last
  // end of the class
}; // behind the class

namespace names {
int n_rename_me; // changed
int   last; // last
// end of the namespace
} // behind the namespace
// end of the file
