// The time for the name of a template must not double with each level of its
// arguments.

struct End {
  static constexpr int length = 0;
};
template <class First, class Rest> struct List {
  static constexpr int length = Rest::length + 1;
  typedef Rest Tail;
  First first;
};
template <class T> static int lengthOf() { return T::length; }

// clang-format off
template <class T>
struct Derived : List<T, List<int, List<T, List<int,
                 List<T, List<int, List<T, List<int,
                 List<T, List<int, List<T, List<int,
                 List<T, List<int, List<T, List<int, End>>>>>>>>>>>>>>>> {
  int number;
};

template <class T>
static List<T, List<int, List<T, List<int,
       List<T, List<int, List<T, List<int,
       List<T, List<int, List<T, List<int,
       List<T, List<int, List<T, List<int, End>>>>>>>>>>>>>>>> result(T value) {
  return {value};
}

template <class T>
static int names(T value) {
  typename List<T, List<int, List<T, List<int,
           List<T, List<int, List<T, List<int,
           List<T, List<int, List<T, List<int,
           List<T, List<int, List<T, List<int, End>>>>>>>>>>>>>>>>::Tail tail = {value};
  return tail.first + tail.length + lengthOf<List<T, List<int, List<T, List<int,
                                             List<T, List<int, List<T, List<int,
                                             List<T, List<int, List<T, List<int,
                                             List<T, List<int, List<T, List<int, End>>>>>>>>>>>>>>>>>();
}
// clang-format on

int main() {
  Derived<long> derived = {};
  return derived.length == 16 && result(5).first == 5 && names(2) == 2 + 15 + 16
             ? 0
             : 1;
}
