// Types that a class declares after the member functions that use them.
template <typename T> struct table {
  int sum(const T *p, int n) const {
    int s = 0;
    for (index i = 0; i < n; ++i)
      s += p[i];
    if (index j = n)
      s += j;
    while (index k = s > 100 ? 1 : 0)
      s -= k;
    switch (index m = n) {
    case 1:
      s += m;
    }
    for (value v : list{{1, 2}}.v)
      s += v;
    try {
      throw 1;
    } catch (value e) {
      s += e;
    }
    auto f = [](value a) {
      value b = a;
      return b;
    };
    return s + f(1);
  }
  typedef int index;
  typedef T value;
  struct list {
    T v[2];
  };
};

struct plain {
  int loops(int n) {
    int s = 0;
    for (index i = 0, j = 1; i < n; ++i)
      s += j;
    for (list l = {{1, 2}}, k = l; s < n + 1; ++s)
      s += k.v[0];
    for (int i = 0; index j = n - i; ++i)
      s += j;
    for (index v : list{{1, 2}}.v)
      s += v;
    return s;
  }
  int conditions(int n) {
    int s = 0;
    if (index i = 0; i < n)
      s = i;
    switch (index i = 2; i + n) {
    default:
      s += i;
    }
    if (index *p = &s)
      ++*p;
    return s;
  }
  int declarations(int n) {
    list l = {{1, 2}}, *p = &l;
    static index q = 2;
    auto [x, y] = list{{n, 4}}.v;
    index a[2] = {x, y}, g(index);
    list h(color, const list &);
    color c = green;
    return p->v[1] + q + a[0] + a[1] + c + sizeof(g(1)) +
           sizeof(h(red, list()));
  }
  int expressions(int n) {
    index *made = new index(3), three = *made;
    delete made;
    return static_cast<index>(n) + index(3) + (index)4L + three +
           list{{5, 6}}.v[green] + int(sizeof(list));
  }
  int classes() {
    struct in : list {
      color z;
      index get(list l) {
        index y = l.v[0];
        return y + z;
      }
    } a;
    a.v[0] = 3;
    a.z = green;
    auto f = [](list a, color c) -> index { return a.v[c]; };
    return a.get(a) + f({{1, 2}}, red);
  }
  using index = int;
  struct list {
    int v[2];
  };
  enum color { red, green };
};

int main() {
  int a[2] = {3, 4};
  if (table<int>().sum(a, 2) != 14)
    return 1;
  plain p;
  if (p.loops(3) != 14)
    return 2;
  if (p.conditions(1) != 3)
    return 3;
  if (p.declarations(3) != 24)
    return 4;
  if (p.expressions(1) != 25)
    return 5;
  return p.classes() == 5 ? 0 : 6;
}
