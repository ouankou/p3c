// A call can have any expression as its function.
#include <new>

typedef int (*function)(int);

static int twice(int value) { return 2 * value; }
static int thrice(int value) { return 3 * value; }

struct holder {
  function member;
  function get() const { return member; }
  function operator()() const { return member; }
  function operator[](int) const { return thrice; }
  function &operator*() { return member; }
};
struct converted {
  operator function() const { return twice; }
};

template <typename T> static int call(T callee) {
  return (true ? callee : callee)(1) + (0, callee)(1) + (&*callee)(1);
}

template <function First, typename T> struct caller {
  T second;
  int run() {
    const int result = (First)(1) + (*&second)(1);
    return result + (second = First)(1);
  }
};

int run() {
  function pointer, *address = &pointer, items[2] = {twice, thrice};
  holder object = {twice}, *place = &object;
  function holder::*member = &holder::member;
  int result = (pointer = twice)(1);
  result += (0, thrice)(2) + (*address)(3);
  result += object.member(4) + place->member(5);
  result += (object.*member)(6) + (place->*member)(7);
  result += object.get()(8) + object()(9) + object[0](10) + (*object)(11);
  result += converted()(12) + function(thrice)(13) + function{twice}(14);
  result += static_cast<function>(thrice)(15) + (+twice)(16);
  result += (!result ? nullptr : pointer)(17);
  address = items;
  result += (*address++)(18);
  result += (*address--)(19);
  result += (*++address)(20);
  result += [](int value) { return value + 1; }(21);
  result += (+[](int value) { return value + 1; })(22);
  function *created = new function(twice);
  result += (*created)(23) + ({ pointer; })(24);
  delete created;
  result += (*new (address) function(thrice))(25);
  result += (__extension__ pointer)(26);
  result += (__atomic_load_n(&pointer, __ATOMIC_RELAXED))(27);
  return result + call(thrice) + caller<twice, function>{thrice}.run();
}

int main() { return run() == 835 ? 0 : 1; }
