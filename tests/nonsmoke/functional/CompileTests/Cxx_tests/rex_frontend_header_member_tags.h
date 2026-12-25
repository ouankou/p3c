#ifndef REX_FRONTEND_HEADER_MEMBER_TAGS_H
#define REX_FRONTEND_HEADER_MEMBER_TAGS_H

// Typedefs and aliases that define their type, in a header: at namespace scope,
// in a class, in a nested class, and in class templates.

using direct_alias = struct alias_tag {
  int a;
};
using pointer_alias = enum alias_kind { alias_first = 3 } *;

struct members {
  typedef struct {
    int a;
  } unnamed;
  typedef struct tagged {
    int a;
  } tagged_name, *tagged_pointer;
  typedef enum { first, second = 5 } unnamed_kind;
  typedef enum kind { third = 7 } kind_name;
  typedef union {
    int a;
    float b;
  } unnamed_union;
  using alias = struct member_tag {
    int c;
  };
  using alias_kind = enum { fourth = 9 };
  typedef struct introduced *(*function)(struct also_introduced *);

  unnamed u;
  tagged_pointer p;
  unnamed_kind k;

private:
  typedef struct {
    int hidden;
  } private_type;
  private_type h;

public:
  int sum() {
    h.hidden = 1;
    return u.a + p->a + k + h.hidden;
  }
};

namespace outer {
struct enclosing {
  struct nested {
    typedef struct {
      int a;
    } unnamed;
    typedef enum { value = 11 } unnamed_kind;
  };
  nested::unnamed u;
};
} // namespace outer

template <class T> struct pattern {
  typedef struct {
    T a;
  } unnamed;
  typedef struct tagged {
    T a;
  } tagged_name;
  typedef enum { value = 13 } unnamed_kind;
  using alias = struct member_tag {
    T c;
  };
  unnamed u;
  tagged_name t;
  alias c;
};

template <> struct pattern<char> {
  typedef struct {
    int b;
  } unnamed;
  unnamed u;
};

template <class T> struct pattern<T *> {
  typedef struct {
    T *c;
  } unnamed;
  unnamed u;
};

// The argument gives the type under the enum, which has to hold a pointer.
template <class T> struct integer_for {
  enum kind : T { none };
};

// Typedefs of classes that are local to a function.
template <class T> int local_pattern(T value) {
  struct local {
    typedef int first;
    using second = T;
    typedef struct {
      T b;
    } third;
    T a;
  };
  local l = {value};
  typename local::first f = l.a;
  typename local::second s = f;
  typename local::third t = {s};
  return t.b;
}

inline int local_class(int value) {
  struct local {
    typedef int first;
    using second = int;
    typedef struct {
      int b;
    } third;
    using fourth = struct fourth_tag {
      int c;
    };
    int a;
  };
  local l = {value};
  local::first f = l.a;
  local::second s = f;
  local::third t = {s};
  local::fourth u = {t.b};
  return u.c;
}

inline int local_sum() { return local_pattern(4) + local_class(5); }

inline int header_sum() {
  members::tagged_name t = {2};
  members m;
  m.u.a = 1;
  m.p = &t;
  m.k = members::second;
  outer::enclosing e;
  e.u.a = 4;
  pattern<int> i;
  i.u.a = 1;
  i.t.a = 2;
  i.c.c = 3;
  pattern<char> c;
  c.u.b = 4;
  pattern<int *> p;
  p.u.c = &i.u.a;
  return m.sum() + e.u.a + i.u.a + i.t.a + i.c.c + c.u.b + *p.u.c +
         members::third + members::fourth + outer::enclosing::nested::value +
         pattern<int>::value;
}

#endif
