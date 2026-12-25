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

// The same holds for each declarator of one declaration.  Functions that share
// a declaration are source, except in a linkage block.
typedef struct rex_dto_header_tag {
  int value;
} rex_dto_header_name, *rex_dto_header_pointer;
typedef int (*rex_dto_header_group_t)(struct rex_dto_hgt *),
    (*rex_dto_header_group_u)(struct rex_dto_hgu *);
extern int rex_dto_header_group_f(struct rex_dto_hgf *),
    rex_dto_header_group_g(struct rex_dto_hgg *);
extern int (*rex_dto_header_group_v)(struct rex_dto_hgv *),
    (*rex_dto_header_group_w)(struct rex_dto_hgw *);
extern struct rex_dto_hgs *rex_dto_header_group_h(int), *rex_dto_header_group_x;
extern struct rex_dto_hgr *(*rex_dto_header_group_y)(int),
    *(*rex_dto_header_group_z)(int);

extern "C" {
using rex_dto_header_c_alias = struct rex_dto_hca *;
extern int rex_dto_header_c_f(struct rex_dto_hcf *),
    rex_dto_header_c_g(struct rex_dto_hcg *);
extern int (*rex_dto_header_c_v)(struct rex_dto_hcv *),
    (*rex_dto_header_c_w)(struct rex_dto_hcw *);
}

struct rex_dto_header_group_class {
  static int rex_dto_header_x, rex_dto_header_y;
  int rex_dto_header_method(struct rex_dto_header_argument *),
      *rex_dto_header_field;
};

inline int rex_dto_header_function() {
  extern int rex_dto_header_local_f(struct rex_dto_hlf *);
  int (*rex_dto_header_local)(struct rex_dto_hl *) = 0;
  return rex_dto_header_local != 0;
}
