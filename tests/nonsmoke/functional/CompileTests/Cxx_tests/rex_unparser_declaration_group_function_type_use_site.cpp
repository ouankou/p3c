// A member of a comma-separated declaration is emitted by its group, but the
// types it writes itself are qualified at the member, where the type unparser
// reads them.  Here the qualified types sit in the return types and dynamic
// exception specifications of function members, free and class members alike,
// and in the parameters of a returned function pointer.

namespace lib {
struct Value {
  int x;
};
typedef int Count;
struct Error {};
template <class T> struct Box {
  T value;
};
} // namespace lib

int count_object, (*count_factory())(lib::Count), take_value(lib::Value);
lib::Value value_object, *value_function(lib::Value *);
int box_object, take_box(lib::Box<int>), (*box_factory())(lib::Box<char>);
void may_throw() throw(lib::Error), may_also_throw() throw(lib::Error);
lib::Box<int> make_box(), make_other_box();

struct Holder {
  int value;
  lib::Box<int> make(), remake();
  void check() throw(lib::Error), recheck() throw(lib::Error);
};

int (*count_factory())(lib::Count) { return 0; }
int take_value(lib::Value value) { return value.x; }
lib::Value *value_function(lib::Value *value) { return value; }
int take_box(lib::Box<int> box) { return box.value; }
int (*box_factory())(lib::Box<char>) { return 0; }
void may_throw() throw(lib::Error) {}
void may_also_throw() throw(lib::Error) {}
lib::Box<int> make_box() {
  lib::Box<int> box = {1};
  return box;
}
lib::Box<int> make_other_box() { return make_box(); }
lib::Box<int> Holder::make() {
  lib::Box<int> box = {value};
  return box;
}
lib::Box<int> Holder::remake() { return make(); }
void Holder::check() throw(lib::Error) {}
void Holder::recheck() throw(lib::Error) {}

int main() {
  lib::Value value = {3};
  lib::Box<int> box = {4};
  Holder holder = {2};
  may_throw();
  may_also_throw();
  holder.check();
  holder.recheck();
  return take_value(*value_function(&value)) + take_box(box) - 7 +
         holder.remake().value + make_other_box().value - 3 +
         (count_factory() != 0) + (box_factory() != 0) + count_object +
         box_object + value_object.x;
}
