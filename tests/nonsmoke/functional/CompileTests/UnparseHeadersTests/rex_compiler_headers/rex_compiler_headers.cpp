#include <cstdlib>
#include <rex_library.h>
#include <vector>

#include "endian.h"

#ifndef htobe32
#error "<cstdlib> found the endian.h of the program"
#endif

int main() {
  std::vector<int> values;
  values.push_back(rex_endian_value());
  values.push_back(rex_library_value());
  int sum = 0;
  for (int value : values)
    sum += value;
  return sum == 32 ? 0 : 1;
}
