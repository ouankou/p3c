// Code in a header of the program and code that uses the header
#include "rex_outliner_header_code.h"

const int limit = 2;

static int in_source(int start) {
  box one{start};
#pragma rose_outline
  {
    int values[limit] = {next(), 0};
    start += one.grow(1) + work(limit) + 100 * values[0];
    counter += 100;
  }
  return start;
}

int main() {
  box one{3};
  int errors = work(5) == 20 ? 0 : 1;
  errors += one.grow(4) == 7 && one.size == 7 ? 0 : 2;
  errors += counter == 12 ? 0 : 4;
  next();
  errors += in_source(1) == 1 + 2 + 2 + 200 && counter == 114 ? 0 : 8;
  errors += next() == 3 ? 0 : 16;
  return errors;
}
