// A local class of an out-of-line member function of a system class template
// is completed after the translation unit with one enclosing template level:
// the class's, which the member's definition repeats.
#include "rex_frontend_out_of_line_member_local_class_owner.hpp"

int main() {
  rex_buffer<int, char> buffer;
  buffer.data = nullptr;
  buffer.append(1);
  return 0;
}
