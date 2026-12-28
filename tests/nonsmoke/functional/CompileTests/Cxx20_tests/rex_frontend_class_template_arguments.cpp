// Template parameters of class types, and pointers to parts of objects as
// template arguments.  Every specialization has the value of its argument, and
// a use of the parameter stands for one unnamed object.
struct point {
  int x, y;
  bool operator==(const point &) const = default;
};

// Functions, with all ways to write an argument
template <point p> int sum() { return p.x * 10 + p.y; }
template <point p = point{7, 8}> int preset() { return p.x * 10 + p.y; }
template <point... ps> int total() { return (ps.x + ... + 0); }
constexpr point known{1, 2};
constexpr point make(int value) { return {value, value + 1}; }

int functions() {
  if (sum<point{1, 2}>() != 12 || sum<{3, 4}>() != 34 || sum<known>() != 12)
    return 1;
  if (sum<make(5)>() != 56 || sum<point{}>() != 0 || sum<{}>() != 0)
    return 2;
  if (preset() != 78 || preset<known>() != 12 ||
      total<point{1}, {2, 3}, known>() != 4)
    return 3;
  return &sum<known> == &sum<point{1, 2}> ? 0 : 4;
}

// Classes, their specializations and their variables
template <point p> struct box {
  static constexpr int value = p.x;
  int get() const { return p.x * 10 + p.y; }
};
template <> struct box<point{3, 4}> {
  int get() const { return 99; }
};
template <point p, class T> struct pair {
  static constexpr int kind = 1;
};
template <point p> struct pair<p, int> {
  static constexpr int kind = 10 + p.x;
};
template <class T> struct pair<point{1, 2}, T *> {
  static constexpr int kind = 3;
};
template <point p> int take(box<p> parameter) { return parameter.get() + p.y; }
template <auto v> struct any {
  static constexpr auto value = v;
};
template <point p> constexpr int doubled = p.x * 2;
using made = box<point{1, 2}>;
box<{5, 6}> global;
box<known> other;
struct derived : box<point{6, 5}> {};

int classes() {
  made first;
  auto second = other;
  const point *address = &any<point{9, 1}>::value;
  if (take(first) != 14 || second.get() != 12 || global.get() != 56 ||
      box<{3, 4}>().get() != 99 || derived().get() != 65)
    return 5;
  if (pair<known, int>::kind != 11 || pair<known, char *>::kind != 3 ||
      pair<known, char>::kind != 1)
    return 6;
  return address->x == 9 && any<known>::value == known && doubled<point{4}> == 8
             ? 0
             : 7;
}

// A class with a constructor: a string as an argument
template <unsigned long N> struct name {
  char text[N];
  constexpr name(const char (&source)[N]) {
    for (unsigned long i = 0; i < N; i++)
      text[i] = source[i];
  }
  constexpr unsigned long size() const { return N - 1; }
};
template <name n> unsigned long length() { return n.size(); }
template <name n> struct tagged {
  static const char *text() { return n.text; }
};
template <name... n> unsigned long lengths() { return (n.size() + ...); }

int strings() {
  tagged<"left"> left;
  tagged<"right"> right;
  if (left.text()[0] != 'l' || right.text()[0] != 'r')
    return 8;
  return length<"abc">() == 3 && lengths<"", "a", "bc">() == 3 ? 0 : 9;
}

// All kinds of members
int numbers[3] = {1, 2, 3};
struct base {
  int first;
};
struct inner {
  short list[3];
  bool flag;
};
struct all : base {
  inner nested;
  double real;
  const char *none;
  int *element;
  int &reference;
  int all::*member;
  int (*function)();
  char letter;
  enum kinds { one, two } kind;
};
union either {
  int whole;
  float real;
};
int seven() { return 7; }
template <all a> int use() {
  return a.first + a.nested.list[1] + a.nested.list[2] + (int)a.real +
         a.letter + a.kind + (a.none == nullptr) + *a.element + a.reference +
         a.*a.member + a.function();
}
template <either e> float real() { return e.real; }

int members() {
  constexpr all object{{1},         {{1, 2, 3}, true}, 4.5,         nullptr,
                       &numbers[1], numbers[2],        &all::first, seven,
                       5,           all::two};
  if (use<object>() != 1 + 2 + 3 + 4 + 5 + 1 + 1 + 2 + 3 + 1 + 7)
    return 10;
  return real<either{.real = 2.5f}>() == 2.5f ? 0 : 11;
}

// Pointers and references to parts of objects
struct whole : base {
  int list[2];
  point corner;
} object{{20}, {21, 22}, {23, 24}};
int *pointer = &numbers[0];
template <int *p> int get() { return *p; }
template <int &r> int &refer() { return r; }
template <int *p> struct at {
  static int get() { return *p; }
};
template <int **p> int twice() { return **p; }
struct link {
  const base *parent;
  const int *end;
};
template <link l> int inherited() { return l.parent->first + l.end[-1]; }
template <const int *end> int last() { return end[-1]; }

int parts() {
  if (get<&numbers[1]>() != 2 || get<&numbers[2]>() != 3 ||
      get<numbers>() != 1 || at<&numbers[1]>::get() != 2)
    return 12;
  if (&refer<numbers[2]>() != numbers + 2 ||
      &refer<object.corner.y>() != &object.corner.y ||
      get<&object.list[1]>() != 22 || get<object.list>() != 21)
    return 13;
  return get<&object.first>() == 20 && twice<&pointer>() == 1 &&
                 inherited<{&object, object.list + 2}>() == 42 &&
                 inherited<{&object, &object.first + 1}>() == 40 &&
                 last<&object.corner.x + 1>() == 23
             ? 0
             : 14;
}

// All uses of a parameter with the same value mean the same object
template <point p> const point *address() { return &p; }
template <point p> const point &refer_to() { return p; }
template <point p> const int *member() { return &p.y; }

int identities() {
  const point *first = address<known>();
  if (first != address<{1, 2}>() || first != &refer_to<point{1, 2}>() ||
      member<known>() != &first->y)
    return 18;
  return address<{2, 1}>() != first && address<{2, 1}>()->x == 2 ? 0 : 19;
}

// Members that are templates, also of a class that depends on a parameter
struct owner {
  template <point p> int sum() const { return p.x * 10 + p.y; }
  template <int *p> static int get() { return *p; }
  template <int &r> int &refer() { return r; }
  template <point p> static constexpr int value = p.x;
};
template <class T> int dependent(T t) {
  return t.template sum<point{5, 6}>() + t.template sum<{7, 8}>() +
         T::template value<{9}>;
}
template <point... ps> int outer() { return (owner().sum<ps>() + ...); }

int member_templates() {
  owner object;
  owner *pointer = &object;
  if (object.sum<{1, 2}>() != 12 || pointer->sum<known>() != 12 ||
      object.value<{4}> != 4)
    return 15;
  if (object.get<&numbers[1]>() != 2 || pointer->get<numbers>() != 1 ||
      &object.refer<numbers[2]>() != &numbers[2])
    return 16;
  return dependent(object) == 143 && outer<known, {1, 1}>() == 23 ? 0 : 17;
}

int main() {
  int (*tests[])() = {functions, classes,    strings,         members,
                      parts,     identities, member_templates};
  for (auto test : tests)
    if (int result = test())
      return result;
  return 0;
}
