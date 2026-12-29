// A call can have any expression as its function.
#include <stdarg.h>

typedef int (*function)(int);
struct holder {
  function member;
};

static int twice(int value) { return 2 * value; }
static int thrice(int value) { return 3 * value; }

static int apply(int count, ...) {
  va_list list;
  va_start(list, count);
  int result = va_arg(list, function)(count) + va_arg(list, function)(count);
  va_end(list);
  return result;
}

static int run(void) {
  function pointer, *address = &pointer, items[2] = {twice, thrice};
  struct holder object = {twice};
  int result = (pointer = twice)(1);
  result += ({ pointer; })(2) + (pointer ?: thrice)(2) + (&*pointer)(2);
  result += (0, thrice)(3) + (*address)(4) + (**address)(5) + items[1](6);
  result += object.member(7) + (&object)->member(8);
  result += (result ? pointer : thrice)(9) + ((function)thrice)(10);
  result += (function){twice}(11) + ((struct holder){thrice}).member(12);
  address = items;
  result += (*address++)(13);
  result += (*address--)(14);
  result += (*++address)(15);
  result += (!result ? 0 : pointer)(16) + (__extension__ pointer)(17);
  result += __builtin_choose_expr(1, pointer, 0)(18);
  result += _Generic(1, int: twice, default: thrice)(19);
  result += (__atomic_load_n(&pointer, __ATOMIC_RELAXED))(20);
  return result + apply(13, twice, thrice);
}

int main(void) { return run() == 553 ? 0 : 1; }
