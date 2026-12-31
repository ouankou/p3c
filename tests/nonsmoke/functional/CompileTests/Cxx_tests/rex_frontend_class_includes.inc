enum Color { red = 1, green };
struct Inner {
  int value = 4;
  int twice() const { return 2 * value; }
};
Inner inner;
int get() const { return inner.twice() + first; }
int later() const;
