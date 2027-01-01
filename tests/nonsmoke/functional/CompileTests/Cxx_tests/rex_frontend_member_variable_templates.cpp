// Instances of a class's variable templates can name what functions behind the
// class declare.

struct Values {
  struct Pair {
    int first, second;
  };
  template <class T> static constexpr int size = sizeof(T);
  template <class T, class U> static constexpr int kind = 1;
  template <class T> static int count;
  template <class T> static T object;
  template <auto value> static constexpr auto same = value;

  static constexpr int pair = size<Pair>;
  int numbers[size<int>] = {};

  int sum(int number = size<short>) const { return number + size<Pair>; }
};
template <class T> constexpr int Values::kind<T, int> = 2;
template <> constexpr int Values::kind<char, char> = 3;
template <class T> int Values::count = sizeof(T);
template <class T> T Values::object = T();
template int Values::object<int>;

namespace shapes {
template <class T> struct Box {
  struct Inner {
    template <class U> static constexpr int sum = sizeof(T) + sizeof(U);
  };
  template <class U> static int number;

  int local() {
    struct Local {
      T values[2];
    };
    return Inner::template sum<Local> + number<Local>;
  }
};
template <class T> template <class U> int Box<T>::number = sizeof(U);
} // namespace shapes

static int first() {
  struct Local {
    char value;
  };
  return ++Values::count<Local>;
}

static int second() {
  struct Local {
    char values[9];
  };
  return ++Values::count<Local>;
}

static bool of_types() {
  struct Local {
    int value = 2;
    int twice() const { return 2 * value; }
  };
  enum Number { one = 1, two };
  auto add = [](int number) { return number + 1; };
  Values::object<Local>.value += 1;
  return Values::size<Local> == sizeof(int) &&
         Values::size<decltype(add)> == 1 && Values::kind<Local, Number> == 1 &&
         Values::kind<Number, int> == 2 && Values::object<Local>.twice() == 6 &&
         Values::object<Local *> == nullptr && add(Values::same<two>) == 3 &&
         shapes::Box<Local>::Inner::sum<char> == sizeof(int) + 1;
}

static bool of_values() {
  static constexpr int number = 7;
  return Values::same<number> == 7 && *Values::same<&number> == 7;
}

int main() {
  const bool separate = first() == 2 && first() == 3 && second() == 10;
  return separate && of_types() && of_values() && Values().sum() == 10 &&
                 Values::pair == 8 && Values::kind<char, char> == 3 &&
                 Values::object<int> == 0 && shapes::Box<char>().local() == 5
             ? 0
             : 1;
}
