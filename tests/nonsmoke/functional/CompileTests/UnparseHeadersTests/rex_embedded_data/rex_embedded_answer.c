// The test puts files with other sizes next to the output, so that each of
// these conditions would have another answer there.
#include "first/rex_embedded_answer.h"
#include "first/rex_embedded_macros.h"
#include <rex_embedded_system.h>

// Only the directory of the header has this file.
#if __has_embed("only.txt")
enum { source_has_data = 1 };
#elif __has_embed("source.txt") == __STDC_EMBED_FOUND__
enum { source_has_data = 2 };
#else
enum { source_has_data = 3 };
#endif

static int has_nothing(void) {
  int result = 0;
#if __has_embed("empty.txt") == __STDC_EMBED_EMPTY__ /* no data */ &&          \
    __has_embed("source.txt" limit(0)) == __STDC_EMBED_EMPTY__
  result = 1;
#endif
  return result;
}

// Each condition also counts.
#if __COUNTER__ == 0 && __has_embed("source.txt") && __COUNTER__ == 1
#define COUNTED 1
#elif __COUNTER__ == 2
#define COUNTED 2
#endif
#if __has_embed("only.txt") && __COUNTER__
#define COUNTED 3
#endif
#if __COUNTER__ == 3
enum { counter_is_right = COUNTED == 1 };
#else
enum { counter_is_right = 0 };
#endif

static const int list[] = {
    1,
#if __has_embed("only.txt")
    2,
#endif
    3,
};

int main(void) {
  return header_has_data == 1 && MACRO_HAS_DATA == 1 && source_has_data == 2 &&
                 system_has_data == 1 && has_nothing() && counter_is_right &&
                 sizeof list == 2 * sizeof(int) && list[1] == 3
             ? 0
             : 1;
}

#if __has_embed("only.txt")
#error "this is behind the last declaration"
#endif
