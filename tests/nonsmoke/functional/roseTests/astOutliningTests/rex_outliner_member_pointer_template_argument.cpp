// The outlined statement passes pointers to members as template arguments.
// &rex_holder::rex_field names the member; it is not a use of an implicit
// object, so the outlined code needs no receiver.  Issue #104 tracks moving
// this call into a new file.
struct rex_holder {
  int rex_field;
  int rex_method() { return rex_field + 1; }
};

template <int rex_holder::*rex_member> int rex_read(rex_holder &rex_object) {
  return rex_object.*rex_member;
}

template <int (rex_holder::*rex_member)()>
int rex_read(rex_holder &rex_object) {
  return (rex_object.*rex_member)();
}

int main() {
  rex_holder rex_object = {41};
  int rex_value = 0;
#pragma rose_outline
  rex_value = rex_read<&rex_holder::rex_field>(rex_object) +
              rex_read<&rex_holder::rex_method>(rex_object);
  return rex_value == 83 ? 0 : 1;
}
