// Classes with an anonymous union whose members have a destructor.  The class
// doesn't destroy such a union.

int destroyed;
struct text {
  int n;
  text(int i) : n(i) {}
  ~text() { ++destroyed; }
};
class optional {
  union {
    char none;
    text value;
  };
  bool has;

public:
  optional() : none(), has(false) {}
  optional(int i) : value(i), has(true) {}
  ~optional() {
    if (has)
      value.~text();
  }
  int number() const { return has ? value.n : 0; }
};
struct mixed {
  text first;
  struct {
    int a;
  };
  union {
    int i;
    float f;
  };
  mixed() : first(1), a(2), i(3) {}
  ~mixed() {}
};
template <typename T> struct storage {
  union {
    T value;
  };
  storage() {}
  ~storage() {}
};

int main() {
  {
    optional a, b(2);
    if (a.number() != 0 || b.number() != 2)
      return 1;
  }
  if (destroyed != 1)
    return 2;
  {
    mixed m;
    if (m.a != 2 || m.i != 3)
      return 3;
  }
  { storage<text> s; }
  return destroyed - 2;
}
