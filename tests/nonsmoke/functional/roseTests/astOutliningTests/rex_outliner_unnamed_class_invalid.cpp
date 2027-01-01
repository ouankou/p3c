// Two files have two classes `derived`, so the function in the separate file
// couldn't recognize the object of the source file with every compiler.
#include "rex_outliner_unnamed_class.h"

derived object;
base *known = &object;

int main() {
  int errors = 1;
#pragma rose_outline
  {
    errors = dynamic_cast<derived *>(known) == nullptr;
  }
  return errors;
}
