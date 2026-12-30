// Constructions such as Length(1), whose class has default arguments that the
// caller can't name

namespace units {

static int hidden(int value = 40) { return value; }

class Length {
  static int secret() { return 500; }
  enum Scale { millimeter = 1000 };

public:
  int value;
  Length(int first, int second = secret(), int third = hidden(),
         int fourth = millimeter)
      : value(first + second + third + fourth) {}
  explicit Length(const char *text, int line = __LINE__)
      : value(text[0] + line) {}
};

struct Distance : Length {
  using Length::Length;
  ~Distance() {}
};

template <class T> struct Box {
  T content;
  Box(T value, T other = T(hidden())) : content(value + other) {}
};

struct Pair {
  int first, second;
};

} // namespace units

template <class T> static int make(int number) { return T(number).value; }

static int measure(const units::Length &length) { return length.value; }

int main() {
  int failures = 0;
  failures += units::Length(1).value != 1541;
  failures += measure(units::Length(2)) != 1542;
  failures += units::Length{3}.value != 1543;
  failures += units::Length(4, 100).value != 1144;
  failures += ((units::Length)5).value != 1545;
  failures += static_cast<units::Length>(6).value != 1546;
  failures += units::Distance(7).value != 1547;
  failures += units::Distance{8}.value != 1548;
  failures += units::Length("a").value <= 'a';
  failures += units::Box<int>(9).content != 49;
  failures += units::Box<double>{0.5}.content != 40.5;
  failures += make<units::Length>(10) != 1550;
  failures += make<units::Distance>(11) != 1551;
  failures += units::Pair{1, 2}.second != 2;
  const units::Length lengths[] = {units::Length(12), 13};
  failures += lengths[0].value + 1 != lengths[1].value;
  auto length = units::Length(units::Length(14).value);
  failures += length.value != 1554 + 1540;
  return failures;
}
