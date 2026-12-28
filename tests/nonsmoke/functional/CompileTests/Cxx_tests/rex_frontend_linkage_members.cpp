// Declarations with a language linkage that are written outside of their class
// or namespace, in linkage blocks and with a linkage of their own.

extern "C++" {
template <typename T> struct box {
  static int count;
  struct part;
  int size() { return 1; }
  T *find();
};
struct plain {
  struct nested {
    int get();
  };
  enum color : int;
  static int first, second;
  int get();
  template <typename T> int convert(T);
  template <typename T> struct inner;
};
}

extern "C++" {
template <> int box<int>::size() { return 2; }
template <> int box<int>::count = 3;
template <> struct box<int>::part {
  int value = 4;
};
template <typename T> int box<T>::count = 5;
template <typename T> struct box<T>::part {
  int value = 6;
};
template <typename T> T *box<T>::find() { return nullptr; }
int plain::get() { return 7; }
int plain::nested::get() { return 8; }
int plain::first = 9, plain::second = 10;
enum plain::color : int { red = 11 };
template <typename T> int plain::convert(T) { return 12; }
template <typename T> struct plain::inner {
  int value = 13;
  T *find();
};
template <typename T> T *plain::inner<T>::find() { return nullptr; }
}

extern "C++" struct single {
  static int count;
  int get();
};
extern "C++" int single::count = 14;
extern "C++" int single::get() { return 15; }
extern "C++" template <> int box<short>::size() { return 23; }
extern "C++" template <> struct box<char> {
  int value = 16;
};
extern "C++" template <typename T> struct box<T *> {
  static int count;
  struct part;
  int value = 17;
};
extern "C++" {
template <> int box<int *>::count = 18;
}
extern "C++" template <> struct box<int *>::part {
  int value = 19;
};

namespace outer {
int free(int);
extern int variable;
extern "C++" {
namespace inner {
int get();
struct member {
  int get();
};
} // namespace inner
int inner::get() { return 20; }
int inner::member::get() { return 21; }
}
} // namespace outer
extern "C++" int outer::free(int a) { return a; }
extern "C++" {
int outer::variable = 22;
}

int main() {
  if (box<int>().size() != 2 || box<int>::count != 3 ||
      box<int>::part().value != 4 || box<long>().size() != 1 ||
      box<long>::count != 5 || box<long>::part().value != 6 ||
      box<long>().find() != nullptr)
    return 1;
  if (plain().get() != 7 || plain::nested().get() != 8 || plain::first != 9 ||
      plain::second != 10 || plain::red != 11 || plain().convert(1) != 12 ||
      plain::inner<int>().value != 13 || plain::inner<int>().find() != nullptr)
    return 2;
  if (single::count != 14 || single().get() != 15 || box<char>().value != 16 ||
      box<int *>().value != 17 || box<int *>::count != 18 ||
      box<int *>::part().value != 19 || box<short>().size() != 23)
    return 3;
  if (outer::inner::get() != 20 || outer::inner::member().get() != 21 ||
      outer::free(1) != 1 || outer::variable != 22)
    return 4;
  return 0;
}
