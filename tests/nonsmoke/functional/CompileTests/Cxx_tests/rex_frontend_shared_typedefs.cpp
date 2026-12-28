// Typedefs that share their specifiers, in several parts of a namespace.

namespace lib {
typedef int number, *pointer;
} // namespace lib

namespace lib {
typedef long size, sizes[2], (*measure)(number);
typedef struct part {
  number value;
} part, *part_pointer;
namespace detail {
typedef enum { small, large } kind, *kind_pointer;
}
} // namespace lib

namespace lib {
namespace detail {
typedef struct {
  kind value;
} box, boxes[2];
} // namespace detail
inline long twice(number n) { return 2 * n; }
} // namespace lib

int main() {
  lib::number n = 3;
  lib::pointer p = &n;
  lib::sizes both = {1, 2};
  lib::measure m = lib::twice;
  lib::part q = {4};
  lib::part_pointer r = &q;
  lib::detail::kind k = lib::detail::large;
  lib::detail::kind_pointer l = &k;
  lib::detail::boxes b = {{lib::detail::small}, {*l}};
  lib::size sum = m(*p) + both[1] + r->value + b[1].value;
  return sum == 13 ? 0 : 1;
}
