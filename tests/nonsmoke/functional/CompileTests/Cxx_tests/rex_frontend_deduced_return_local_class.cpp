// A deduced return type can name a class defined in the function's own body.
// Translating the return type reaches that class before the body, which
// must still own it, whether the function is in the main file or a header.

#include "rex_frontend_deduced_return_local_class.hpp"

inline auto make_local() {
  struct Local {
    int value;
    Local(int v) : value(v) {}
  };
  return Local(1);
}

auto make_counter() {
  struct Counter {
    int count = 0;
    int next() { return ++count; }
  };
  return Counter();
}

auto make_after_statement() {
  int base = 3;
  struct After {
    int value;
  };
  return After{base};
}

int main() {
  auto counter = make_counter();
  counter.next();
  return make_local().value + make_header_local().value + counter.next() +
         make_after_statement().value - 8;
}
