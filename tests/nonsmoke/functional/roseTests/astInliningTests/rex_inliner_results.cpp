// How inlined functions make their results: a copy of an instance's body can
// need casts for types without a single-word name, and a result needs a
// variable that can be declared without a value.

template <class T> struct row {
  T data[3];
  T sum() const {
    T result = T();
    for (int i = 0; i < 3; ++i)
      result = T(result + data[i]);
    return result;
  }
  T braces() const { return T{} + T{data[0]} + T{T(data[1] + 1)}; }
  T zero() {
    T value = T{};
    return value;
  }
};

template <class T> struct holder {
  T *data;
  T *get(T *other) {
    typedef T *pointer;
    pointer result = pointer(other);
    return result ? result : pointer();
  }
};

// The cleanup may not use the initializer of a member as its value.
struct counted {
  int values[2] = {1, 1};
  int copies = 0;
  counted() {}
  counted(const counted &other) : copies(other.copies + 1) {
    values[0] = other.values[0];
    values[1] = other.values[1];
  }
  int sum() const { return values[0] + values[1]; }
};

counted named(int first) {
  counted result;
  result.values[0] = first;
  if (first > 5)
    return result;
  result.values[1] = first;
  return result;
}

int copies(const counted &object) { return object.copies; }

// These calls stay.
struct pair {
  int a, b;
};
struct full {
  int value;
  full(int x) : value(x) {}
};
pair list(int n) { return {n, n + 1}; }
full converted(int n) { return n; }
int next(int n) { return n + 1; }
int global = next(4);

int main() {
  row<unsigned long> longs = {{1, 2, 3}};
  unsigned long sum = longs.sum();
  unsigned long braces = longs.braces();
  unsigned long zero = longs.zero();
  if (sum != 6 || braces != 4 || zero != 0)
    return 1;

  row<double> doubles = {{1.5, 2, 3}};
  double total = doubles.sum();
  double half = doubles.braces();
  if (total != 6.5 || half != 4.5)
    return 2;

  int number = 5;
  holder<int> pointers = {&number};
  int *same = pointers.get(pointers.data);
  if (same != &number)
    return 3;

  counted first = named(3);
  counted second = named(8);
  counted third = first;
  third.copies += 5;
  int six = first.sum();
  int nine = second.sum();
  int made = copies(third) - copies(first);
  if (six != 6 || nine != 9 || made != 6)
    return 4;

  pair both = list(1);
  full one = converted(7);
  return both.b == 2 && one.value == 7 && global == 5 ? 0 : 5;
}
