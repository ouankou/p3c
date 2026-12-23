// The typedef, the aliases and the class of a header that is not unparsed are
// semantic, and own none of the tags first declared in their declarators.  Its
// variable and its function's body are source, like those of the main file.
typedef int (*rex_dto_header_typedef)(struct rex_dto_ht *);
using rex_dto_header_alias = int (*)(struct rex_dto_ha *);
using rex_dto_header_base_alias = struct rex_dto_hb *;
extern struct rex_dto_hr *(*rex_dto_header_variable)(struct rex_dto_hv *);

struct rex_dto_header_class {
  static int (*rex_dto_header_member)(struct rex_dto_hm *);
  typedef int (*rex_dto_header_member_typedef)(struct rex_dto_hc *);
};

inline int rex_dto_header_function() {
  int (*rex_dto_header_local)(struct rex_dto_hl *) = 0;
  return rex_dto_header_local != 0;
}
