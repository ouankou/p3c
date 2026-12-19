/* Every declarator of a comma-separated declaration repeats the shared
   declaration specifiers, but only the first declarator writes them: a tag
   defined or first declared there belongs to that declarator.  A later
   declarator, including a function or a pointer to function, only uses it.
   A function first declared in such a declaration can be defined later. */

struct Shared {
  int x;
} shared_object, shared_function(void);
struct FunctionFirst {
  int x;
} function_first(void), function_second(void);
struct Forward *forward_object, *forward_function(void);
struct ForwardFirst *forward_first(void), *forward_second(void);
enum Choice { CHOICE_A, CHOICE_B } choice_object, choice_function(void);
union Either {
  int i;
  float f;
} either_object, either_function(void);
struct {
  int x;
} anonymous_object, anonymous_function(void);
static struct Internal {
  int x;
} internal_object, internal_function(void);
struct Pointers {
  int x;
} *pointer_object, (*pointer_to_function)(void), pointer_function(int);
struct Outer {
  struct Inner {
    int y;
  } inner;
} outer_object, outer_function(void);
int declared_object, declared_function(void);
typedef struct Named {
  int x;
} Named, NamedFunction(void);

/* A later function also names another tag in its own parameters. */
struct Parameter {
  int y;
};
struct WithParameter {
  int x;
} with_parameter_object, with_parameter_function(struct Parameter *p);

/* A function member whose return type is a pointer to function writes its
   own parameter types, including a tag first declared there. */
typedef int Count;
int count_object, (*count_factory(void))(Count value);
void (*callback_factory(void))(struct Callback *argument), callback_after(void);

struct Forward {
  int x;
};
struct ForwardFirst {
  int x;
};

struct Shared shared_function(void) {
  struct Shared s = {1};
  return s;
}
struct FunctionFirst function_first(void) {
  struct FunctionFirst s = {2};
  return s;
}
struct FunctionFirst function_second(void) { return function_first(); }
struct Forward *forward_function(void) { return forward_object; }
struct ForwardFirst *forward_first(void) { return 0; }
struct ForwardFirst *forward_second(void) { return forward_first(); }
enum Choice choice_function(void) { return CHOICE_B; }
union Either either_function(void) {
  union Either e;
  e.i = 3;
  return e;
}
static struct Internal internal_function(void) { return internal_object; }
struct Pointers pointer_function(int value) {
  struct Pointers p = {value};
  return p;
}
struct Outer outer_function(void) {
  struct Outer o;
  o.inner.y = 4;
  return o;
}
int declared_function(void) { return declared_object; }
NamedFunction named_function;
Named named_function(void) {
  Named n = {5};
  return n;
}
struct WithParameter with_parameter_function(struct Parameter *p) {
  struct WithParameter w = {p->y};
  return w;
}
int (*count_factory(void))(Count value) { return 0; }
void callback_after(void) {}

int block_scope(void) {
  struct Local {
    int x;
  } local_object, local_function(void), (*local_pointer)(void) = 0;
  local_object.x = 6;
  return local_object.x + (local_pointer != 0);
}

int main(void) {
  struct Inner inner = {4};
  struct Parameter parameter = {8};
  int sum = shared_function().x + function_second().x +
            (forward_second() != 0) + (forward_function() != 0) +
            (int)choice_function() + either_function().i +
            internal_function().x + pointer_function(7).x +
            outer_function().inner.y - inner.y + declared_function() +
            named_function().x + with_parameter_function(&parameter).x +
            (count_factory() != 0) + block_scope();
  callback_after();
  shared_object.x = choice_object + anonymous_object.x + either_object.i +
                    (pointer_object != 0) + (pointer_to_function != 0) +
                    outer_object.inner.y + count_object +
                    with_parameter_object.x;
  return sum + shared_object.x - 33;
}
