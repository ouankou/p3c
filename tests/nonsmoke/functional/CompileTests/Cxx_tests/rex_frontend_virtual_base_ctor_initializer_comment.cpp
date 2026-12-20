// A comment in a constructor's initializer list keeps its place among the
// written initializers.  The constructor of a class with a virtual base also
// has an initializer for that base that no source writes.

struct Base {
  Base() : value(1) {}
  explicit Base(int v) : value(v) {}
  int value;
};

struct Middle : virtual Base {
  Middle(int v) : Base(v), middle(v) {}
  int middle;
};

struct Other {
  Other(int v) : other(v) {}
  int other;
};

struct Leading : Middle {
  Leading(int v)
      // before the first initializer
      : Middle(v) {}
};

struct Between : Middle, Other {
  Between(int v)
      : Middle(v)
        // between two initializers
        ,
        Other(v), member(v) {}
  int member;
};

struct Trailing : Middle {
  Trailing(int v) : Middle(v), member(v) /* after the last initializer */ {}
  int member;
};

struct Written : Middle {
  Written(int v)
      : Base(v) // the virtual base, written
        ,
        Middle(v) {}
};

int main() {
  Leading leading(2);
  Between between(3);
  Trailing trailing(4);
  Written written(5);
  return leading.value + leading.middle + between.value + between.middle +
         between.other + between.member + trailing.value + trailing.member +
         written.value + written.middle - 28;
}
