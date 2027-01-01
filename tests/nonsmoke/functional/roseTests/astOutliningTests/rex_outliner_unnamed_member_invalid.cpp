// Two files have two functions `derived::get`.
#include "rex_outliner_unnamed_class.h"

int main() {
  int errors = 1;
  int (derived::*function)() const = &derived::get;
#pragma rose_outline
  {
    errors = function != &derived::get;
  }
  return errors;
}
