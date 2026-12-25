// A function hides each struct and enum below, so a use of the type is only
// valid with the keyword that it is written with.  Losing one keyword breaks
// the generated file.
#include <typeinfo>

struct rex_owner {
  int member;
};
struct rex_tag {
  int value;
};
void rex_tag(int);
enum rex_kind { rex_kind_one };
void rex_kind(int);

// Aliases and typedefs.
using rex_alias = struct rex_tag *;
using rex_alias_kind = enum rex_kind;
using rex_alias_parameter = int (*)(struct rex_tag *);
using rex_alias_return = struct rex_tag *(*)(int);
using rex_alias_member = int (rex_owner::*)(struct rex_tag *);
using rex_alias_introduces = int (*)(struct rex_alias_tag *);
typedef int (rex_owner::*rex_typedef_member)(struct rex_tag *);

// Variables.
extern struct rex_tag *rex_variable;
extern int (*rex_variable_parameter)(struct rex_tag *);
extern int (rex_owner::*rex_member_parameter)(struct rex_tag *);
extern struct rex_tag *(rex_owner::*rex_member_return)(int);
extern struct rex_tag *rex_owner::*rex_member_object;
extern struct rex_tag rex_owner::*rex_member_value;
extern enum rex_kind rex_owner::*rex_member_kind;

// Templates.
template <class T> using rex_alias_template = struct rex_tag *;
template <class T> using rex_alias_template_kind = enum rex_kind;
template <class T>
using rex_alias_template_parameter = int (*)(struct rex_tag *);
template <class T> struct rex_tag *rex_template_variable = 0;
template <> struct rex_tag *rex_template_variable<int> = 0;
template <class T> struct rex_tag *rex_template_variable<T *> = 0;
template struct rex_tag *rex_template_variable<char>;
template <class T> enum rex_kind rex_template_kind = rex_kind_one;
template <class T> int (*rex_template_parameter)(struct rex_tag *) = 0;
template <> int (*rex_template_parameter<int>)(struct rex_tag *) = 0;
template <class T> int (*rex_template_parameter<T *>)(struct rex_tag *) = 0;
template <class T, struct rex_tag *P = nullptr> struct rex_non_type {};
template <enum rex_kind K> int rex_non_type_function();

// Template arguments.
template <class T> struct rex_box {
  T *held;
};
extern rex_box<struct rex_tag> rex_box_tag;
extern rex_box<int (*)(struct rex_tag *)> rex_box_parameter;
extern rex_box<struct rex_tag *(int)> rex_box_return;
template <class T> int rex_pick(T) { return 1; }
template int rex_pick<struct rex_tag *>(struct rex_tag *);
template <> int rex_pick<enum rex_kind>(enum rex_kind) { return 2; }

// Members.
struct rex_members {
  struct rex_tag *method(int);
  static struct rex_tag *static_method(struct rex_tag *);
  struct rex_tag *operator()(int);
  operator struct rex_tag *();
  template <class T> struct rex_tag *member_template(T);
  template <class T> static struct rex_tag *static_template;
  template <class T> static int (*static_template_parameter)(struct rex_tag *);
  static int (*static_parameter)(struct rex_tag *);
  using alias = int (*)(struct rex_tag *);
};
template <class T> struct rex_tag *rex_members::static_template = 0;
template <class T>
int (*rex_members::static_template_parameter)(struct rex_tag *) = 0;
struct rex_tag *rex_members::method(int) { return 0; }
template <class T> struct rex_template_members {
  struct rex_tag *method(int);
  struct rex_tag *operator()(int);
  int (*field)(struct rex_tag *);
};

// Expressions and statements.
template <class T> int rex_call(T function) { return function(); }
struct rex_keep {
  template <class T> rex_keep(T) {}
};
const std::type_info &rex_type_info = typeid(struct rex_tag *);

int rex_statements(struct rex_tag *start) {
  if (struct rex_tag *current = start)
    return current->value;
  while (struct rex_tag *current = start)
    return current->value;
  for (; struct rex_tag *current = start;)
    return current->value;
  try {
    throw start;
  } catch (struct rex_tag *caught) {
    return caught->value;
  } catch (const struct rex_tag &caught) {
    return caught.value;
  }
}

int main() {
  int (rex_owner::*member)(struct rex_tag *) = 0;
  using local_alias = int (*)(struct rex_tag *);
  struct rex_tag *made = new struct rex_tag;
  struct rex_tag *copied = new struct rex_tag(*made);
  struct rex_tag *several = new struct rex_tag[2];
  struct rex_tag **pointer = new struct rex_tag *;
  enum rex_kind *kind = new enum rex_kind;
  rex_keep *kept = new rex_keep([] {
    struct rex_local {
      int value;
    };
    struct rex_local local = {1};
    return local.value;
  });
  return member == 0 && made && copied && several && pointer && kind && kept &&
                 sizeof(struct rex_tag) == sizeof(int)
             ? 0
             : rex_call([] { return 1; });
}
