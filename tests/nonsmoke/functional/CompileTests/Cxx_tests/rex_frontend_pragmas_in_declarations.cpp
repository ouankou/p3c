// Pragmas inside of declarations and expressions. The test expects each one
// once and in order, so they are numbered. The ones between enumerators and
// parameters stay where they are.
enum plain {
  first,
#pragma rex_note 1
#pragma rex_note 2
  second = 1 +
#pragma rex_note 3
           1,
  third
#pragma rex_note 4
  ,
  fourth,
#pragma rex_note 5
};
typedef enum {
  red,
#pragma rex_note 6
  green
} color;

int add(
#pragma rex_note 7
    int a,
#pragma rex_note 8
    int b = 1
#pragma rex_note 9
);
int unnamed(int,
#pragma rex_note 10
            int),
    variadic(const char *,
#pragma rex_note 11
             ...);

int
#pragma rex_note 12
    values[
#pragma rex_note 13
        3];
int (*callback)(int,
#pragma rex_note 14
                int);

template <typename T,
#pragma rex_note 15
          int N>
T scale(T a) {
  return a * N;
}
template <typename T>
T sum(T a,
#pragma rex_note 16
      int b) {
  enum local {
    one = 1,
#pragma rex_note 17
    two
  };
  return a + b + two;
}
template int sum(int,
#pragma rex_note 18
                 int);
template <>
long sum(long a,
#pragma rex_note 19
         int b) {
  return a - b;
}

template <typename T> struct box {
  enum class kind : int {
#pragma rex_note 20
    small,
    large
  } size;
  box(T a,
#pragma rex_note 21
      int b);
  template <typename U>
  T get(U a,
#pragma rex_note 22
        const int b[2]) const;
  friend int peek(const box &a,
#pragma rex_note 23
                  int b) {
    return a.value + b;
  }
  T value;
};
template <typename T>
box<T>::box(T a,
#pragma rex_note 24
            int b)
    : size(kind::large), value(a + b) {}
template <typename T>
template <typename U>
T box<T>::get(U a,
#pragma rex_note 25
              const int b[2]) const {
  return value + a + b[1];
}

int main() {
  const box<int> three(1, 2);
  auto difference = [](int a,
#pragma rex_note 26
                       int b) { return a - b; };
  const int numbers[2] = {4,
#pragma rex_note 27
                          5};
  if (add(2) != 3 || second != 2 || fourth != 4 || green != 1)
    return 1;
#pragma rex_note 28
  else if (scale<int, 3>(2) != 6 || sum(1, 2) != 5 || sum(3L, 1) != 2)
    return 2;
  return difference(three.get(1, numbers), peek(three, 6)) + values[0];
}

int add(int a,
#pragma rex_note 29
        int b) {
  return a + b;
}
