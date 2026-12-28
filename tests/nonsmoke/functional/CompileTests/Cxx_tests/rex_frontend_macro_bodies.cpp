// Bodies of classes and namespaces that begin or end in a macro.

#define LIBRARY_BEGIN                                                          \
  namespace library {                                                          \
  namespace detail {
#define LIBRARY_END                                                            \
  }                                                                            \
  }
#define CLASS(name) struct name {
#define END                                                                    \
  }                                                                            \
  ;
#define OPEN {
#define CLOSE }

LIBRARY_BEGIN
#ifdef NEVER_DEFINED
static const unsigned alignment = 4;
#else
static const unsigned alignment = 8;
#endif

// The first brace after the macro is not the one of the namespace.
static const unsigned shared = 64;
static const unsigned allocated = 32;

struct Page {
  int size;
};
LIBRARY_END

CLASS(First)
// A comment ahead of the first member.
int a;
struct Inner {
  int value;
};
int b; // the last member
END

    struct Second OPEN int a;
struct Inner {
  int value;
} inner;
CLOSE;

namespace values OPEN int number = 1;
struct Pair {
  int value;
} pair = {2};
CLOSE

LIBRARY_BEGIN
struct Header {
  Page page;
};
inline unsigned sum() { return alignment + shared + allocated; }
LIBRARY_END

int main() {
  int failures = library::detail::sum() != 104;
  library::detail::Header header = {{3}};
  failures += header.page.size != 3;
  First first = {1, 2};
  First::Inner inner = {3};
  Second second = {4, {5}};
  failures += first.a + first.b + inner.value != 6;
  failures += second.a + second.inner.value != 9;
  failures += values::number + values::pair.value != 3;
  return failures;
}
