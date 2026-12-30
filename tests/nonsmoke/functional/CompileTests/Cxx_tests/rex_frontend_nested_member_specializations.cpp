// Classes that are specialized for one instance of a class template two or more
// classes further out
template <class T> struct outer {
  struct middle {
    struct inner {
      int value = 1;
      struct last {
        int value = 2;
      };
    };
    struct later;
    union number {
      int whole;
      char byte;
    };
  };
};
template <> struct outer<int>::middle::inner;
template <> struct outer<int>::middle::inner {
  int other = 4;
  int get() const;
};
int outer<int>::middle::inner::get() const { return other; }
template <> struct outer<int>::middle::later {
  int value = 5;
};
template <> struct outer<char>::middle::inner::last {
  int value = 6;
};
template <> union outer<long>::middle::number {
  long whole;
};

namespace space {
template <class T, class U> struct pair {
  template <class V> struct member {
    struct part {
      static const int value = 1;
    };
  };
};
} // namespace space
template <> template <> struct space::pair<int, char>::member<long>::part {
  static const int value = 7;
};

int main() {
  if (outer<int>::middle::inner().get() != 4 ||
      outer<int>::middle::later().value != 5 ||
      outer<char>::middle::inner().value != 1 ||
      outer<char>::middle::inner::last().value != 6 ||
      outer<long>::middle::inner::last().value != 2)
    return 1;
  outer<long>::middle::number number;
  number.whole = 8;
  if (number.whole != 8 || sizeof(outer<int>::middle::number) != sizeof(int) ||
      sizeof(number) != sizeof(long))
    return 2;
  if (space::pair<int, char>::member<long>::part::value != 7 ||
      space::pair<int, char>::member<int>::part::value != 1)
    return 3;
  return 0;
}
