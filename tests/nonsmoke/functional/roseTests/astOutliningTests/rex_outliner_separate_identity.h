// The separate file includes this header, too, and has its own copies of what
// belongs to one file only.
#ifndef REX_OUTLINER_SEPARATE_IDENTITY_H
#define REX_OUTLINER_SEPARATE_IDENTITY_H

static int header_next() { return 9; }
static bool is_header_next(int (*function)()) {
  return function == header_next;
}
static constexpr int (*header_static)() = header_next;
inline constexpr int (*header_inline)() = header_next;
inline constexpr const char *header_name = "name";
struct header_class {
  static constexpr int (*member)() = header_next;
};
static int header_count(int n) {
  static int calls = 0;
  return n + ++calls;
}
static int header_count(double n) {
  static int calls = 10;
  return (int)n + ++calls;
}
template <typename T> static int header_counted(T n) {
  static int calls = 20;
  return (int)n + ++calls;
}
namespace header_space {
namespace {
struct hidden {
  static int make() { return 4; }
  int get() const { return 5; }
};
} // namespace
} // namespace header_space

#endif
