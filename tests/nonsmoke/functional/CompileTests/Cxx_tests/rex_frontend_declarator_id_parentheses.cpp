// A declarator-id written in parentheses keeps them, whatever the reason.
// `(rex_pick)` keeps the same-named function-like macro from expanding, in
// members as well as in free functions; `(::C::s)` keeps `::` from continuing
// the type name; the rest are written that way.  Parentheses around the
// declarator-id together with its parameters or array bounds, as
// `INT (::rex_free(int))`, group the same declarator as `INT
// (::rex_free)(int)`.

#define rex_pick(a, b) ((a) + (b) + 1000)

typedef int INT;

struct Picker {
  static int(rex_pick)(int a, int b);
  int(rex_scale)(int a) const { return a * factor; }
  int factor;
};

int(Picker::rex_pick)(int a, int b) { return a < b ? a : b; }

int(rex_pick)(int a, int b) { return a > b ? a : b; }

template <class T> T(rex_pick)(T a, T b, T c) { return a + b + c; }

int rex_free(int a) { return a + 2; }

struct Befriends {
  friend INT(::rex_free(int));
};

struct C {
  static INT s;
  static INT values[2];
  static INT grid[2];
  static INT twice(int a);
  template <class T> static T(rex_pick)(T a);
};

INT(::C::s) = 4;
INT(::C::values)[2] = {5, 6};
INT(::C::grid[2]) = {7, 8};
INT(::C::twice(int a)) { return 2 * a; }
auto(rex_trailing)(int a) -> int { return a - 1; }
template <class T> T(::C::rex_pick)(T a) { return a + 1; }

// The parentheses enclose a specialization's template arguments.
template <class T> int(rex_var) = 1;
template <> int(rex_var<int>) = 2;
template <class T> int(rex_var<T *>) = 3;

int(counts)[3] = {1, 2, 3};
static int(single) = 7;

int main() {
  Picker picker = {2};
  int(local) = 3;
  int total = (Picker::rex_pick)(4, 9) + (picker.rex_scale)(5) +
              (rex_pick)(8, 2) + (rex_pick)(1, 2, 3) + C::s + C::values[1] +
              (C::rex_pick)(9) + counts[2] + single + local + rex_free(1) +
              C::grid[1] + C::twice(2) + rex_trailing(3) + rex_var<char> +
              rex_var<int> + rex_var<int *>;
  return total - 84;
}
