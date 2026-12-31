/* A region includes some of its statements, and so does the code around it. */
#include <stdio.h>
#include <stdlib.h>

static int inside(int limit) {
  int total = 0;
#pragma rose_outline
  {
    total += 1;
#define OP +
#include "rex_outliner_included_sum.inc"
#undef OP
    total *= 2;
  }
#define OP -
#include "rex_outliner_included_sum.inc"
#undef OP
  return total;
}

static int region(int limit) {
  int total = 0;
  if (limit > 0) {
#include "rex_outliner_included_region.inc"
  }
  return total;
}

static int types(int n) {
  int total = 0;
#pragma rose_outline
  {
#include "rex_outliner_included_types.inc"
    struct Own {
      int first;
#include "rex_outliner_included_members.inc"
    } own = {n, 2, green};
    enum Name {
#include "rex_outliner_included_names.inc"
      three
    } name = three;
    Holder holder = {{own.first, own.b}};
    total += holder.pair.a * holder.pair.b * TYPES_FACTOR + name + two;
  }
  return total;
}

/* The conditionals of these files have overlapping line numbers. */
static int conditionals(int limit) {
  int total = 0;
#include "rex_outliner_included_first.inc"
#pragma rose_outline
  {
#include "rex_outliner_included_middle.inc"
  }
#include "rex_outliner_included_last.inc"
#pragma rose_outline
  {
    total += 1000;
  }
  return total;
}

/* Files of system directories stay included. */
static int system_files(int n) {
  int total = 0;
#include <string.h>
  const int list[] = {
#include <rex_outliner_system_list.inc>
      , 4,
#include "rex_outliner_included_list.inc"
  };
#define FACTOR 10
#include <rex_outliner_system_code.inc>
#pragma rose_outline
  {
    for (unsigned i = 0; i < sizeof(list) / sizeof(*list); ++i)
      total += list[i] * n;
  }
  int FACTOR = 2;
  return total * FACTOR + (int)strlen("abc");
}

int main(void) {
  if (inside(4) != 8 || region(3) != 12 || types(3) != 35 ||
      conditionals(3) != 1464 || system_files(3) != 189) {
    printf("%d %d %d %d %d\n", inside(4), region(3), types(3),
           conditionals(3), system_files(3));
    abort();
  }
  return 0;
}
