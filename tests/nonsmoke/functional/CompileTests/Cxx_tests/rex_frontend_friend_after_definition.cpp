// A friend declaration can name a function defined before the class, at
// namespace scope or in another class.  The definition stays where the
// source writes it.

struct Counter;

int peek(const Counter &counter);
int twice(const Counter &counter);

namespace N {
int bump(Counter &counter);
}

struct Other;

struct Holder {
  friend int adl(Other *) { return 1; }
};

struct Counter {
  friend int peek(const Counter &);
  friend int ::twice(const Counter &);
  friend int ::twice(const Counter &);
  friend int N::bump(Counter &);

  Counter() : value(2) {}

private:
  int value;
};

int peek(const Counter &counter) { return counter.value; }
int twice(const Counter &counter) { return counter.value * 2; }

namespace N {
int bump(Counter &counter) { return ++counter.value; }
} // namespace N

int late(const struct Late &late);

struct Late {
  Late() : secret(5) {}

private:
  friend int late(const Late &);
  int secret;
};

int late(const Late &value) { return value.secret; }

struct Other {
  friend int adl(Other *);
};

int defined_first(int x) { return x + 1; }

namespace M {
int defined_first(int x) { return x + 2; }
} // namespace M

struct Befriends {
  friend int defined_first(int);
  friend int ::defined_first(int);
  friend int M::defined_first(int);
};

int main() {
  Counter counter;
  Late late_value;
  return peek(counter) + twice(counter) + N::bump(counter) + late(late_value) +
         adl(static_cast<Other *>(0)) + defined_first(0) + M::defined_first(0) -
         18;
}
