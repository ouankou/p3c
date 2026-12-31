// Classes include some of their members.

struct Box {
  int first = 1;
#include "rex_frontend_class_includes.inc"
  int last = 9;
};

int Box::later() const { return last + first; }

template <typename T> struct Holder {
  T first;
#include "rex_frontend_class_includes.inc"
};

template <typename T> int Holder<T>::later() const { return green; }

int main() {
  const Box box;
  const Holder<int> holder{5};
  return box.get() == 9 && box.later() == 10 && Box::green == 2 &&
                 holder.get() == 13 && holder.later() == 2
             ? 0
             : 1;
}
