// Constructors that a class inherits, called with the default arguments of the
// constructor in the base class

static int calls = 0;
static int next() { return ++calls; }

struct Length {
  int value;
  Length(int first, int second = next(), int third = 100)
      : value(first + 10 * second + third) {}
  Length(const char *text, char unit = 'm') : value(text[0] + unit) {}
};

struct Distance : Length {
  using Length::Length;
};

struct Closer : Distance {
  int extra = 5;
  using Distance::Distance;
};

struct Shared : virtual Length {
  using Length::Length;
};

template <class T> struct Box {
  T content;
  Box(T value, T other = T(7)) : content(value + other) {}
};

template <class T> struct Crate : Box<T> {
  using Box<T>::Box;
};

struct Holder {
  Distance distance{"a"};
  Closer closer = Closer(3);
};

static Distance convert(int number) { return number; }
static int measure(const Closer &closer = "b") { return closer.value; }

int main() {
  int failures = 0;
  Distance distance(1);
  failures += distance.value != 1 + 10 + 100;
  Distance braces{1, 2};
  failures += braces.value != 1 + 20 + 100;
  Distance text = "c";
  failures += text.value != 'c' + 'm';
  text = 6;
  failures += text.value != 6 + 20 + 100;
  Closer closer(2);
  failures += closer.value + closer.extra != 2 + 30 + 100 + 5;
  Shared shared(4);
  failures += shared.value != 4 + 40 + 100;
  Crate<double> crate(0.5);
  failures += crate.content != 7.5;
  Crate<int> number = 3;
  failures += number.content != 10;
  Holder holder;
  failures += holder.distance.value != 'a' + 'm';
  failures += holder.closer.value != 3 + 50 + 100;
  Distance *made = new Distance("d");
  failures += made->value != 'd' + 'm';
  delete made;
  Distance list[2] = {5, "e"};
  failures += list[0].value != 5 + 60 + 100;
  failures += list[1].value != 'e' + 'm';
  failures += convert(8).value != 8 + 70 + 100;
  failures += measure() != 'b' + 'm';
  failures += measure(9) != 9 + 80 + 100;
  return failures;
}
