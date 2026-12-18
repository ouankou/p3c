// The local class of a system class template's member is published in the
// body of the member's pattern, not in the body of the instantiation that
// required it.  A non-dependent local type is shared by the pattern and its
// instantiations.
#include "rex_frontend_pattern_local_class_owner.hpp"

template <class T> int scaled(T value) {
  typedef int Count;
  Count count = 2;
  return count * static_cast<int>(value);
}

int main() {
  rex_vector<int> numbers;
  numbers.data = nullptr;
  numbers.append(1);
  numbers.assign(2.0);
  return scaled(1) + scaled(2.0) - 6;
}
