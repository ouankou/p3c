/* Uses of tags that typedefs of a header introduce. */
#include "rex_frontend_header_typedef_tags.h"

struct source_s {
  int number;
};

static int lengthOf(file_p file) { return file->length; }
static int lengthOfNext(struct file_s *file) { return file->next->length; }
static int numberOf(source_p source) { return source->number; }
static int integerOf(const mixed *value) { return value->integer; }

int main(void) {
  struct file_s second = {2, 0};
  struct file_s first = {1, &second};
  struct source_s source = {3};
  union mixed_u value = {4};
  int failures = 0;
  failures += lengthOf(&first) != 1 || lengthOfNext(&first) != 2;
  failures += numberOf(&source) != 3 || integerOf(&value) != 4;
  return failures;
}
