// The outlined function gets a file of its own, which includes the header, too.
// It still has to use the objects of the source file.
#include "rex_outliner_separate_objects.h"

static const int *const selected = &sizes[1];

int main(void) {
  int errors = 0;
  const int *known = &limit;
  const int *first = sizes;
  const char *text = label;
  int (*function)(int) = record;
#pragma rose_outline
  {
    ++calls;
    errors += record(2) != 3;
    errors += known != &limit || place != known || *place != limit;
    errors += first != sizes || selected != first + 1;
    errors += sum(sizes, 3) != 6 || sizeof(sizes) != 3 * sizeof(int);
    errors += text != label || function != record;
  }
  errors += calls != 3;
  return errors;
}
