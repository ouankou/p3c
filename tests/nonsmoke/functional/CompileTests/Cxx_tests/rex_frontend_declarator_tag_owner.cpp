// A tag first declared inside a written declarator belongs to the variable,
// variable template, alias or alias template that writes it.
// rex_dto_parameter is defined later, and rex_dto_scoped is named by a later
// use.
#include "rex_frontend_declarator_tag_owner.hpp"

extern struct rex_dto_result *(*rex_dto_variable)(struct rex_dto_parameter *);
extern struct rex_dto_shared *(*rex_dto_first)(int), *(*rex_dto_second)(int);
using rex_dto_alias = struct rex_dto_base *;
template <class T> int (*rex_dto_template)(struct rex_dto_pattern *, T) = 0;

template <class T>
using rex_dto_alias_template = int (*)(struct rex_dto_row *, T);

// A template argument can introduce the tag as well.
template <class T> struct rex_dto_box {
  T *pointer;
};
extern rex_dto_box<struct rex_dto_boxed> rex_dto_box_variable;
extern rex_dto_box<rex_dto_box<struct rex_dto_nested>> *rex_dto_box_pointer;
typedef int (*rex_dto_box_typedef)(rex_dto_box<struct rex_dto_packed> *);
using rex_dto_box_alias = rex_dto_box<struct rex_dto_crated>;
int rex_dto_box_function(rex_dto_box<struct rex_dto_sealed> *);

namespace rex_dto_space {
int (*rex_dto_callback)(struct rex_dto_scoped *) = 0;
}

struct rex_dto_class {
  rex_dto_box<struct rex_dto_stored> rex_dto_box_field;
  static int (*rex_dto_member)(struct rex_dto_argument *);
};
int (*rex_dto_class::rex_dto_member)(struct rex_dto_argument *) = 0;

struct rex_dto_parameter {
  int value;
};

int main() {
  rex_dto_parameter parameter;
  parameter.value = rex_dto_header_function();
  rex_dto_space::rex_dto_scoped *scoped = 0;
  rex_dto_alias base = 0;
  int (*rex_dto_local)(struct rex_dto_inner *) = 0;
  rex_dto_box<struct rex_dto_held> rex_dto_box_local;
  rex_dto_box_local.pointer = 0;
  rex_dto_alias_template<int> row = 0;
  using rex_dto_local_alias = struct rex_dto_named;
  rex_dto_local_alias *named = 0;
  for (int (*rex_dto_init)(struct rex_dto_step *) = 0; rex_dto_init != 0;) {
    return 1;
  }
  if (int (*rex_dto_condition)(struct rex_dto_check *) = 0) {
    return 1;
  }
  return parameter.value != 0 || scoped != 0 || base != 0 ||
         rex_dto_box_local.pointer != 0 || row != 0 || rex_dto_local != 0 ||
         named != 0 || rex_dto_template<int> != 0 ||
         rex_dto_space::rex_dto_callback != 0 ||
         rex_dto_class::rex_dto_member != 0;
}
