// A variable, a parameter, a field or a result can be a reference to a
// function.  A call through it converts the function to a pointer to its type,
// not to the prototype that the declaration of the reference writes.
int twice(int value) { return 2 * value; }
int none() { return 1; }

int (&global)(int) = twice;
int (&named)(int argument) = twice;
extern int (&declared)(int);
int (&declared)(int) = twice;

typedef int function_type(int);
function_type &alias = twice;
decltype(twice) &deduced = twice;

struct owner {
  int (&field)(int);
  static int (&member)(int);
  int call() { return field(1) + member(2); }
};
int (&owner::member)(int) = twice;

int (&result())(int) { return twice; }

int parameters(int (&lvalue)(int), int (&&rvalue)(int)) {
  return lvalue(1) + rvalue(2);
}

template <typename Function> int forward(Function &&function) {
  return function(3);
}
template <typename Result> int match(Result (&function)(int)) {
  return function(4);
}

int main() {
  int (&local)(int) = twice;
  int (&&moved)(int) = twice;
  int (&empty)() = none;
  auto &placeholder = twice;
  int (*pointer)(int) = local;
  int (*&pointer_reference)(int) = pointer;
  int (*const constant)(int) = twice;
  decltype(&twice) address = twice;
  decltype(pointer) &same_pointer = pointer;
  auto lambda = [](int (&function)(int)) { return function(5); };

  if (global(1) + named(1) + declared(1) + alias(1) + deduced(1) != 10)
    return 1;
  owner object = {twice};
  if (object.call() != 6 || object.field(1) != 2 || owner::member(1) != 2)
    return 2;
  if (result()(3) != 6 || parameters(twice, twice) != 6)
    return 3;
  if (forward(twice) != 6 || match(twice) != 8 || lambda(twice) != 10)
    return 4;
  if (local(1) + moved(1) + empty() + placeholder(1) != 7)
    return 5;
  if (pointer(1) + pointer_reference(1) + (*pointer_reference)(1) != 6)
    return 6;
  return constant(1) + address(1) + same_pointer(1) == 6 ? 0 : 7;
}
