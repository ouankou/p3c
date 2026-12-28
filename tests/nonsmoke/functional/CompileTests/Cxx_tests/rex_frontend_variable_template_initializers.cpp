// Initializers of variable templates and of their specializations.
struct Size {
  int value;
  constexpr Size(int first) : value(first) {}
  constexpr Size(int first, int second) : value(first * second) {}
};
struct Source {
  static constexpr int get() { return 5; }
};

template <typename T> constexpr T copied = T(1);
template <typename T> constexpr T copied<T *> = T(2);
template <typename T> constexpr T copied<T **> = T{};
template <> constexpr Size copied<Size> = Size(3, 4);
template <> constexpr Size copied<char> = 5;

template <typename T> constexpr T direct(6);
template <typename T> constexpr Size product(2, sizeof(T));
template <typename T> constexpr Size object(Size(9));

template <typename T> constexpr T braced{10};
template <typename T> constexpr T braced<T *>{11};
template <typename T> constexpr int braced<T[2]>[2] = {12, 13};
template <> constexpr Size braced<Size>{2, 7};
template <> constexpr Size braced<char> = {3, 5};
template <> constexpr int braced<short> = {16};

template <typename T> const char *name = "any";
template <typename T> const char *name<T *> = "pointer";
template <typename T> const char *name<T &>{"reference"};
template <typename T> int function = T::get();
template <typename T> int function<T *> = T::get() + 1;
template <typename T> constexpr bool isPointer = false;
template <typename T> constexpr bool isPointer<T *> = true;
template <typename T> constexpr bool isPointer<T *const> = isPointer<T *>;
template <typename T> constexpr T sum = T(8) + T{9};
template <typename T> constexpr T sum<T *> = (T)(17);

struct Host {
  template <typename T> static constexpr T member = T(18);
  template <typename T> static constexpr T member<T *> = T(19);
  template <typename T> static const Size size;
};
template <typename T> const Size Host::size = Size(4, 5);
template <typename T> const Size Host::size<T *> = Size(3, 7);

template <typename T> struct Box {
  template <typename U> static constexpr U inner = U(sizeof(T));
  template <typename U> static constexpr U inner<U *> = U(sizeof(T) + 1);
};

static int checkCopies() {
  int failures = copied<int> != 1 || copied<int *> != 2 || copied<int **> != 0;
  failures += copied<Size>.value != 12 || copied<char>.value != 5;
  return failures;
}

static int checkDirect() {
  int failures = direct<int> != 6 || product<int[2]>.value != 16;
  failures += object<int>.value != 9;
  return failures;
}

static int checkBraces() {
  int failures = braced<int> != 10 || braced<int *> != 11;
  failures += braced<int[2]>[0] != 12 || braced<int[2]>[1] != 13;
  failures += braced<Size>.value != 14 || braced<char>.value != 15;
  failures += braced<short> != 16;
  return failures;
}

static int checkOthers() {
  int failures = name<int>[0] != 'a' || name<int *>[0] != 'p';
  failures += name<int &>[0] != 'r';
  failures += function<Source> != 5 || function<Source *> != 6;
  failures += isPointer<int> || !isPointer<int *> || !isPointer<int *const>;
  failures += sum<int> != 17 || sum<int *> != 17;
  failures += Host::member<int> != 18 || Host::member<int *> != 19;
  failures += Host::size<int>.value != 20 || Host::size<int *>.value != 21;
  failures += Box<char>::inner<int> != 1 || Box<char>::inner<int *> != 2;
  return failures;
}

int main() {
  return checkCopies() + checkDirect() + checkBraces() + checkOthers();
}
