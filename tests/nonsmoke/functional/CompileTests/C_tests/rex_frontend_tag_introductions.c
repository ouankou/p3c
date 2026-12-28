/* Tags that a typedef, a variable or a member of a struct introduces before
   their definition.  In a header, they are translated when main() uses them. */
typedef struct record *record_pointer;
struct record {
  int number;
  struct record *next;
};

extern struct variable *variable;
struct variable {
  int number;
  struct variable *next;
};

struct owner {
  struct owned *owned;
  int number;
};
struct owned {
  int number;
  struct owned *next;
  struct owner *owner;
};

struct outer {
  struct {
    struct deep *deep;
  } inner;
};
struct deep {
  int number;
  struct deep *next;
};

typedef union mixed *mixed_pointer;
union mixed {
  int number;
  union mixed *next;
};

int main(void) {
  int failures = 0;
  struct record record = {1, 0};
  struct variable value = {2, 0};
  struct owned owned = {3, 0, 0};
  struct owner owner = {&owned, 4};
  struct deep deep = {5, 0};
  struct outer outer = {{&deep}};
  union mixed mixed;
  record_pointer pointer = &record;
  mixed_pointer other = &mixed;

  record.next = &record;
  owned.owner = &owner;
  mixed.next = &mixed;
  failures += pointer->next->number != 1;
  failures += value.number != 2 || value.next != 0;
  failures += owner.owned->owner->number != 4;
  failures += outer.inner.deep->number != 5;
  failures += other->next != other;
  return failures;
}
