// Specializations of variable templates with a storage class, which Clang
// accepts although the standard doesn't, and with several declarations.  One
// test links this file with itself, compiled with -DSECOND -Dmain=unused.
template <typename T> int value = 1;
template <> extern int value<int>;
template <> static int value<char> = 2;
template <typename T> extern int value<T *>;
template <typename T> static int value<T &> = 3;
template <> extern thread_local int value<long>;

struct outer {
  template <typename T> static int member;
  template <typename T> static int member<T *>;
  template <> static int member<int>;
  template <> int member<char>;
  template <typename T> static const int constant = 4;
  template <> static const int constant<int> = 5;
  template <> inline static int constant<char> = 6;
  template <typename T> static const int values[];
  template <> const int values<int>[];
};

#ifdef SECOND
int second() {
  value<char> = 20;
  value<int &> = 30;
  return value<int> + value<int *> + value<long>;
}
#else
template <> int value<int> = 7;
template <typename T> int value<T *> = 8;
template int value<int *>;
template <> thread_local int value<long> = 9;
template <typename T> int outer::member = 10;
template <typename T> int outer::member<T *> = 11;
template <> int outer::member<int> = 12;
template <> int outer::member<char> = 13;
template <> const int outer::values<int>[] = {14, 15};
static_assert(sizeof(outer::values<int>) == 2 * sizeof(int), "");
#endif

int second() __attribute__((weak));

int main() {
  const int others = second != nullptr ? second() : 24;
  outer object;
  const int sum = value<short> + value<int> + value<char> + value<int *> +
                  value<int &> + value<long>;
  const int members = outer::member<long> + outer::member<int *> +
                      outer::member<int> + object.member<char>;
  const int constants =
      outer::constant<long> + outer::constant<int> + outer::constant<char>;
  return others == 24 && sum == 30 && members == 46 && constants == 15 &&
                 outer::values<int>[1] == 15
             ? 0
             : 1;
}
