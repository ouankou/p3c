// Directives, and branches that are not compiled, between a declaration and its
// semicolon.
#include "rex_frontend_directives_before_semicolon.h"

void in_header(int *b) { *b = 3; }

extern int array
#ifndef NOT_DEFINED
    [3]
#endif
    ;
int array[3] = {1, 2, 3};

typedef int triple
#if defined(NOT_DEFINED)
    [2];
typedef int other;
#elif 1 // the branch that is compiled
    [3]
#else
    [4], unused
#endif
    ;

struct bits {
  int a
#ifndef NOT_DEFINED
      : 3
#endif
      ;
};

int several(int a
#ifndef NOT_DEFINED
            ,
            int b)
#else
)
#endif
    ;
int several(int a, int b) { return a * b; }

extern int empty_branch(int a)
#ifndef NOT_DEFINED
#endif
    ;
int empty_branch(int a) { return a; }

extern int first, second
#ifdef NOT_DEFINED
    , third; int fourth
#endif
    ;
int first = 4, second = 5;

int main(void) {
  int local
#ifdef NOT_DEFINED
      = 3;
  int more
#else
      = 0
#endif
      ;
  triple t = {0, 0, 7};
  struct bits bits = {2};
  struct unnamed_members members = {.b = 6, .d = 8};
  in_header(&local);
  return local == 3 && array[2] == 3 && sizeof(triple) == 3 * sizeof(int) &&
                 t[2] == 7 && bits.a == 2 && several(2, 3) == 6 &&
                 empty_branch(9) == 9 && first + second == 9 &&
                 members.b + members.d == 14
             ? 0
             : 1;
}
