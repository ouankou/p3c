// A C record is not a scope: a named tag declared in it belongs to the scope
// around it, but the declaration stays where it is written, used or not.
struct outer {
  struct forward;
  struct unused {
    int a;
  };
  enum unused_kind { unused_value };
  int z;
  struct forward *pointer;
  struct {
    struct in_unnamed {
      struct deepest {
        int a;
      };
      struct deepest d;
    };
    union {
      struct introduced *q;
      enum kind { none, some };
      int v;
    };
  };
};
struct forward {
  struct in_unnamed i;
};
// A declarator can be the first to name a tag that a record then declares.
struct from_declarators *file_scope;
struct from_return *returned(void);
typedef struct from_typedef *typedef_name;
struct after_declarators {
  struct from_member *m;
  struct from_member;
  struct from_member *again;
  struct from_declarators;
  struct from_declarators *v;
  struct from_return;
  struct from_return *r;
  struct from_typedef;
  typedef_name t;
  struct {
    struct from_nested *n;
  } nested;
  struct from_nested;
  struct from_function (*f)(struct from_function *);
  struct from_function;
  struct from_function {
    int a;
  } defined;
};
struct from_member {
  int a;
};
struct with_variable {
  struct nested {
    int a;
  };
  struct nested n;
} variable = {{1}};

int parameter(struct in_parameter {
  struct forward_in_parameter;
  enum kind_in_parameter { zero, one };
  struct nested_in_parameter {
    int a;
  };
  enum { unnamed_in_parameter = 2 };
  int z;
} *p) {
  struct nested_in_parameter n = {one};
  enum kind_in_parameter k = one;
  return p->z + n.a + k + unnamed_in_parameter;
}

int main(void) {
  struct outer {
    struct inner {
      struct innermost {
        long a;
      } b;
    } i;
    struct sibling {
      int a;
    };
    struct in_body;
    struct in_body *p;
  } o = {{{2}}, 0};
  struct in_body {
    int a;
  } body = {3};
  struct innermost m = o.i.b;
  struct sibling s = {4};
  struct forward f = {{{some}}};
  o.p = &body;
  struct from_member member = {5};
  struct after_declarators d = {&member, &member};
  d.v = file_scope;
  d.defined.a = d.m->a - d.again->a;
  return m.a + s.a + o.p->a + f.i.d.a + variable.n.a +
         parameter((void *)&variable) + d.defined.a + (d.v != 0) - 16;
}
