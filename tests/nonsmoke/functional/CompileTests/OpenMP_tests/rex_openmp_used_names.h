// Only directives use these functions. p3c translates the names of system
// headers only if something uses them.
#pragma GCC system_header

int *global_value(double);
int global_value(int);

namespace library {
int value(int);
int *value(double);
inline namespace v1 {
int **value(const char *);
}

int other(int);
int *other(double);

using ::global_value;
int **global_value(const char *);

struct base {
  int member(int);
  int *member(double);
};
struct derived : base {
  using base::member;
  int **member(const char *);
};
} // namespace library

namespace facade {
using library::value;
int ***value(char *, int);
} // namespace facade
