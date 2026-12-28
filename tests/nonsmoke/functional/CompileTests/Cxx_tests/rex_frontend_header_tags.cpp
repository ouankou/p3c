// Classes and enumerations that a typedef, variable or member defines as its
// type.  One test puts them into a system header, and main() uses them without
// the declaration that defines them.
extern "C" {
typedef struct pair {
  int a, b;
} pair_type, *pair_pointer;
typedef enum { red = 3, blue } color;
typedef enum tone { low = 5, high } tone_type;
struct late {
  int z;
} later, latest;
enum mode { off = 7, on } modes, *more_modes;
extern struct hidden {
  int h;
} *hidden_pointer;
}

namespace space {
typedef struct point {
  int x;
  enum axis { first = 9, second };
} point_type;
enum class level : char { one = 1, two } levels;
struct outer {
  typedef struct nested {
    int n;
  } nested_type;
  static struct counter {
    int c;
  } counters;
  struct held {
    int q;
    enum state { idle = 11, busy } state;
  } member;
};
inline struct made {
  int m;
} object{4}, other{5};
} // namespace space

typedef struct tree {
  struct tree *left;
  struct leaf {
    int value;
    enum { small = 13, large } size;
  } leaves[2];
} *forest;

template <typename T> struct wrapper {
  typedef struct inside {
    T t;
  } inside_type;
  inside_type value;
};

int main() {
  struct pair p = {1, 2};
  struct late l = {3};
  struct hidden h = {4};
  if (p.b + l.z + h.h + blue + high + on != 2 + 3 + 4 + 4 + 6 + 8)
    return 1;
  if (space::point::second != 10 || space::level::two == space::level::one ||
      space::outer::held::busy != 12 || tree::leaf::large != 14)
    return 2;
  space::outer::nested n = {5};
  space::outer::counter c = {6};
  space::made m{7};
  tree::leaf leaf = {8, tree::leaf::small};
  tree t = {&t, {leaf, leaf}};
  wrapper<int>::inside w = {9};
  return n.n + c.c + m.m + t.left->leaves[1].value + w.t == 35 ? 0 : 3;
}
