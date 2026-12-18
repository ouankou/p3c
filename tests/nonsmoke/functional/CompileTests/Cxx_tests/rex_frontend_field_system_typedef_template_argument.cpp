// A field's written type names a system-header typedef only inside a template
// argument, as `std::vector<std::string>` does.  The typedef is reached through
// the template-id's arguments.
#include "rex_frontend_field_system_typedef_template_argument.hpp"

template <class A> struct Holder {
  A value;
};

struct Record {
  Holder<rex_system::text> single;
  Holder<rex_system::text> left, right;
};

template <class T> struct Wrapper {
  Holder<rex_system::text> field;
  T extra;
};

int main() {
  Record record = {{{'a'}}, {{'b'}}, {{'c'}}};
  Wrapper<int> wrapper = {{{'d'}}, 0};
  return record.single.value.first + record.left.value.first +
                     record.right.value.first + wrapper.field.value.first ==
                 'a' + 'b' + 'c' + 'd'
             ? 0
             : 1;
}
