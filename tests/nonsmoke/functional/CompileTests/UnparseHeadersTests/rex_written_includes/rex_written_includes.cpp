// p3c writes the headers with changed code.  The output has to include these
// headers, also where its text comes from the tokens of the source file.
#include "rex_written_first.h" // a comment behind the directive
#include   "nested/rex_written_second.h" /* one that
                                            has two lines */
#include <cstdio>

int before = 1;
#  include "rex_written_third.h"

struct Values {
  int first = 1;
#include "nested/rex_written_member.h"
  int last = 3;
};

int main() {
  Values values;
  // The headers return 1.  The test changes the value to 2.
  const int sum = first() * 1000 + second() * 100 + third() * 10 + before +
                  values.first + values.member() + values.last;
  std::printf("%d\n", sum);
  return sum == 2227 ? 0 : 1;
}
