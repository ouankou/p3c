// Specializations of templates with and without a definition
template <typename T> int declared(T);
template <> int declared(int) { return 1; }

template <typename T> int defined(T) { return 2; }
template <> int defined(int) { return 3; }

template <typename T> struct table {
  int size();
  int other();
  template <typename U> int member(U);
};
template <> int table<int>::size() { return 4; }
template <> template <> int table<int>::member(int) { return 5; }

int main() {
  table<int> values;
  return declared(1) + defined(1) + defined(2L) + values.size() +
         values.member(1);
}
