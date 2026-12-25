// Tags that a signature, a prototype or an expression introduces: each is
// written once, where the input has it, and belongs to the scope that C gives
// it.
#include "rex_frontend_signature_tags.h"

// A prototype's tag ends with the prototype.
int (*first)(struct later *), (*second)(struct later *);
typedef int (*third)(struct later *);
int (*returns_pointer(int x))(struct later *);
typeof(struct completed_by_variable *) completed;
struct completed_by_variable {
  int a;
} variable = {11};
struct later {
  char c[7];
};

// Two prototypes can define the same name, and a name can be missing.
int (*defines)(struct inner { int a; } *), (*again)(struct inner { long b; } *);
int (*unnamed)(struct { int a; } *);
int (*unnamed_enum)(enum { hidden = 1 } *);
int (*nested)(struct outer { struct middle { int b; } a; } *);
int (*array[2])(struct element { int a; } *);
int (*(*layers)(struct one { int g; } *))(struct two { int h; } *);
int (*sized)(int n, struct measured { int a[3]; } *,
             int (*)[sizeof(struct measured)]);
enum { hidden = 5 };

// A function's return type and parameters define tags that are used again.
struct result { int a; } make(struct result *p) { return *p; }
enum order { up = 4, down } reverse(enum order x) { return x == up ? down : up; }
struct chain { int a; } *next(int x);
struct chain *next(int x) {
  static struct chain last = {6};
  return x ? &last : 0;
}
static int sum(struct pair { int a; } *p, struct pair *q) { return p->a + q->a; }
static int bounded(enum bound { four = 4, five } x, int a[four]) {
  return x == five ? a[3] : 0;
}

// A member of a parameter's tag introduces one, too.
static int members(struct holder {
  struct held { struct deepest { int a; } d; union { int b; char c; }; } i[2], *j;
  enum { member_one = 1, member_two } e;
  struct held *k;
} *p) {
  struct deepest d = p->i[1].d;
  struct held *h = p->k;
  return d.a * 100 + p->j->b * 10 + h->c + (p->e == member_two);
}
int unnamed_members(struct { struct { int a; } i; struct { int b; }; } p) {
  return p.i.a + p.b;
}
typedef void through_typedef(struct { struct in_typedef { int a; } b; } *);
through_typedef declared_by_typedef;

// The first declaration is in an expression.
int size = sizeof(struct from_sizeof *);
struct from_sizeof {
  int a[5];
};

static int in_function(void *p) {
  int k = sizeof(struct local *);
  struct local {
    int a;
    int b;
  } y = {1, 2};
  int (*l)(struct local *) = 0;
  int (*m)(struct written_in_block { int a; } *) = 0;
  typedef int (*t)(struct written_in_typedef { int a; } *);
  t n = 0;
  return __builtin_offsetof(struct local, b) / sizeof(int) + y.b + (k == 0) +
         ((struct from_cast *)p == 0) + (l != 0) + (m != 0) + (n != 0);
}

static int open_node(struct node *n, struct file *f) {
  return n->number + f->flags;
}

int main(void) {
  struct operations operations = {(void *)open_node, 0};
  struct node node = {1};
  struct file file = {2};
  if (((int (*)(struct node *, struct file *))operations.open)(&node, &file) !=
      3)
    return 1;
  struct result r = {9};
  if (make(&r).a != 9 || reverse(up) != down || next(1)->a != 6)
    return 2;
  int numbers[4] = {0, 0, 0, 8};
  if (sum((void *)&r, (void *)&r) != 18 || bounded(5, numbers) != 8)
    return 3;
  completed = &variable;
  if (completed->a != 11 || sizeof(struct later) != 7 || hidden != 5)
    return 4;
  struct like_held { int a, b; } held = {0, 4};
  struct { struct like_held i[2], *j; int e; struct like_held *k; } holder = {
      {{0, 0}, {3, 0}}, &held, 2, &held};
  if (members((void *)&holder) != 345)
    return 7;
  if (size != sizeof(void *) || sizeof(struct from_sizeof) != 5 * sizeof(int))
    return 5;
  return in_function(0) == 4 ? 0 : 6;
}
