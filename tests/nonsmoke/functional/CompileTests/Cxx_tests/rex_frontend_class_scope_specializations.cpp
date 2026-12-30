// Specializations of member templates that are written inside of the class
struct outer {
  template <class T> struct item;
  template <> struct item<int>;
  template <> struct item<int> {
    int value = 2;
    int get() const { return value; }
  };
  template <> class item<char> {
  public:
    int value = 5;
  };
  template <class T> struct item {
    int value = 1;
  };
  template <class T> struct item<T *> {
    int value = 3;
  };
  item<int> first;
  item<char> second;
  item<long> third;
  item<long *> fourth;
  int sum() const {
    return first.get() + second.value + third.value + fourth.value;
  }
  struct deeper {
    template <class T, int N> struct pair {
      static const int size = N;
    };
    template <> struct pair<int, 1> {
      static const int size = 10;
    };
  };
};

// In a class template, too
template <class A> struct generic {
  template <class T> struct item {
    static const int value = 1;
  };
  template <> struct item<int> {
    static const int value = 2;
  };
  int sum() const { return item<int>::value + item<A>::value; }
};

int main() {
  if (outer().sum() != 11 || outer::item<int>().get() != 2)
    return 1;
  if (outer::deeper::pair<int, 1>::size != 10 ||
      outer::deeper::pair<int, 2>::size != 2)
    return 2;
  if (generic<char>().sum() != 3 || generic<int>().sum() != 4 ||
      generic<char>::item<int>::value != 2)
    return 3;
  return 0;
}
