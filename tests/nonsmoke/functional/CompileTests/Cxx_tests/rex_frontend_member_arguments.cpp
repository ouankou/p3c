// Template arguments that name members of classes.  The members of these
// classes can use the same instance.
namespace lib {
template <int (*F)()> struct one {
  static int get() { return 10 * F(); }
};
template <int (*...F)()> struct all {
  static int get() { return (0 + ... + F()); }
};
template <typename T, int *P> struct sum {
  static int get() { return *P + sizeof(T); }
};

struct owner {
  static int call() { return 2; }
  one<call> get() { return {}; }
};

struct first {
  static int call() { return 1; }
  struct deep {
    static int call() { return 2; }
  };
  all<call, deep::call> get();
};
inline all<first::call, first::deep::call> first::get() { return {}; }

struct second {
  static int call() { return 3; }
  template <int (*F)()> struct in {
    static int get() { return F(); }
  };
  all<first::call, second::call> get() { return {}; }
  in<first::deep::call> other(in<call>) { return {}; }
};

struct part {
  static int call() { return 4; }
  struct data {
    char text[3];
  };
  template <int (*F)(), typename T> struct both {
    static int get() { return 10 * F() + sizeof(T); }
  };
  typedef both<call, data> short_both;
  short_both get() { return {}; }
};

struct pointers {
  int value;
  int read() const { return value; }
  template <int pointers::*M, int (pointers::*F)() const> struct by {
    static int get() { return pointers{4}.*M + (pointers{5}.*F)(); }
  };
  by<&pointers::value, &pointers::read> get() { return {}; }
};

struct plain {
  static int item;
};
template <typename T> struct traits {
  static int call() { return 5; }
  typedef sum<T, &plain::item> result;
  result get() { return {}; }
};
} // namespace lib

int lib::plain::item = 4;

int main() {
  int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1
  auto a = lib::owner().get();
  auto b = lib::first().get();
  auto c = lib::second().get();
  auto d = lib::second().other({});
  auto e = lib::part().get();
  auto f = lib::pointers().get();
  auto g = lib::traits<char>().get();
  lib::all<lib::traits<int>::call, lib::second::call> h;
  CHECK(a.get() == 20 && b.get() == 3 && c.get() == 4 && d.get() == 2);
  CHECK(e.get() == 43 && f.get() == 9 && g.get() == 5 && h.get() == 8);
  return errors;
}
