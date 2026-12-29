// Types with the prototype of a function as operands of expressions
#include <cstdarg>
#include <typeinfo>

inline int twice(int value) { return 2 * value; }

inline int apply(int count, ...) {
  va_list list;
  va_start(list, count);
  int result = 0;
  for (int i = 0; i < count; ++i)
    result += va_arg(list, int (*)(int))(i + 1);
  va_end(list);
  return result;
}

inline int allocate() {
  int (**pointer)(int) = new (int (*)(int))(twice);
  int (**array)(int value) = new (int (*[2])(int)){twice, twice};
  int result = (*pointer)(1) + array[1](2);
  delete pointer;
  delete[] array;
  return result;
}

inline bool compare() {
  return typeid(int (*)(int)) == typeid(&twice) &&
         typeid(int (*)(int, char)) != typeid(&twice) &&
         sizeof(int (*)(int value)) == sizeof(void *) &&
         alignof(int (*)(int)) == alignof(void *) &&
         __alignof__(int (*(*)(int))(char)) == alignof(void *);
}

template <typename T> int instantiated(T value) {
  __typeof__(int (*)(T)) function = twice;
  return function(value) + (sizeof(T (*)(T, T)) == sizeof(void *)) +
         (typeid(T (*)(T)) == typeid(int (*)(int)));
}

// Only the operands tell the types of these functions apart.
template <typename T> int select(T, __typeof__(T() + 1) *);
template <typename T> int select(T, __typeof__(*T()) *);
template <typename T> int select(T, __typeof__(T() + 1) *) { return 10; }
template <typename T> int select(T, __typeof__(*T()) *) { return 20; }

inline int run() {
  __typeof__(int (*)(int)) function = twice;
  int value = 0;
  return function(1) + apply(2, twice, twice) + allocate() + compare() +
         instantiated(5) + select(value, &value) + select(&value, &value);
}

int main() { return run() == 57 ? 0 : 1; }
