// Declarations whose text comes from macros in part, as in the headers of the
// C++ library
#include <stddef.h>
#define TRY try
#define CATCH(parameter) catch (parameter)
#define NS ::outer
#define SCOPE ::
#define DEEP outer::inner
#define CALL ::outer::twice

namespace outer {
inline int twice(int   value) { return 2 * value; } // spaces are kept
int half(int value);
namespace inner {
struct unit {
  int size;
  typedef int type;
  enum { one = 1 };
  template <typename T> static T same(T value) { return value; }
};
}
}

struct derived : DEEP::unit {
  DEEP::unit::type member;
};
using DEEP::unit;

template <typename T> int checked(T value) {
  TRY {
    if (value > 9)
      throw value;
    return NS::twice(value) + SCOPE outer::twice(value) + CALL(1);
  }
  CATCH(...) { return -1; }
}
template <typename T> int nested(T value) {
  DEEP::unit local = {value};
  return local.size + DEEP::unit::same<T>(value) +
         DEEP::unit::template same<int>(2) + sizeof(DEEP::unit) +
         DEEP::unit::one;
}
