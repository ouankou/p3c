// Templates for rex_outliner_separate_names.cpp and
// rex_outliner_separate_other_names.cpp. The names of their instances contain
// the names of the objects.

template <int *Counter> struct counted {
  __attribute__((noinline)) static int next() { return ++*Counter; }
};

template <int (*Function)(int)> struct calling {
  __attribute__((noinline)) static int call(int n) { return Function(n); }
};

template <const int *List> __attribute__((noinline)) const int *first_of() {
  static int calls = 0;
  return List + (++calls > 100);
}

// Only outlined code calls it.
template <typename T> T twice(T n) { return 2 * n; }

// Each source file has a class of its own.
namespace {
template <typename T> struct series {
  static T last;
  static T next() { return ++last; }
};
template <typename T> T series<T>::last = 5;
} // namespace

typedef int (*operation)(int);

// Whether the objects of the other source file have the values of that file
bool other_names_are_right();
