// Qualifiers of a type that come from several places: from a typedef name, from
// what is written in front of it, from decltype, or the same one twice.
#define SPACE(number) __attribute__((address_space(number)))

typedef const int constant;
typedef volatile int changing;
typedef volatile constant both;
typedef int *__restrict unique;
typedef changing *const fixed;
typedef int SPACE(2) second_space;
typedef int third_space SPACE(3);
typedef constant row[2];
extern constant number;
constant number = 3;

namespace names {
typedef const int constant;
template <typename T> using constant_of = const T;
template <typename T> struct box {
  typedef const T type;
};
} // namespace names

int plain(volatile constant *p) { return *p; }
int reference(volatile constant &p) { return p; }
int twice(const volatile constant *p) { return *p; }
int alias(const both *p) { return *p; }
int alias(changing *) { return -1; }
int pointers(const unique *p) { return **p; }
int fixed_pointers(volatile fixed *p) { return **p; }
int several(const changing *const volatile *p) { return **p; }
int member_name(volatile names::constant *p) { return *p; }
int instance(volatile names::constant_of<int> *p) { return *p; }
int member_type(volatile names::box<int>::type *p) { return *p; }
int expression(volatile decltype(number) *p) { return *p; }
int type_of(const __typeof__(changing) *p) { return *p; }
int variadic(volatile constant *p, ...) { return *p; }
int optional(volatile constant *p = nullptr) { return p == nullptr ? 3 : 0; }
int array(volatile constant p[2]) { return p[1]; }
int rows(volatile row *p) { return (*p)[1]; }
int function(int (*f)(volatile constant *), constant *p) { return f(p); }
int space(const second_space *p) { return *p; }
int space(const volatile int SPACE(4) *) { return -1; }
int space(volatile third_space *p) { return *p + 1; }
int space(const volatile changing *) { return -2; }

int declared(volatile constant *);
int declared(const volatile int *p) { return *p; }
volatile constant *result(const int *);
const volatile int *result(constant *p) { return p; }

template <typename T> int dependent(volatile names::constant_of<T> *p) {
  return *p;
}
template <typename T>
int dependent_member(volatile typename names::box<T>::type *p) {
  return *p;
}
template <typename T> T load(const T SPACE(1) * p) { return *p; }

struct item {
  volatile constant *member(volatile constant *p) const;
  operator volatile constant *() const { return &number; }
};
const volatile int *item::member(const volatile int *p) const { return p; }

int main() {
  int values[2] = {1, 3};
  int *value = &values[1];
  int *__restrict restricted = value;
  changing *const changing_value = value;
  const volatile int *volatile_value = value;
  auto lambda = [](volatile constant *p) -> volatile constant * { return p; };
  const volatile int *converted = item();
  if (plain(value) != 3 || reference(*value) != 3 || twice(value) != 3 ||
      alias(&number) != 3)
    return 1;
  if (pointers(&restricted) != 3 || fixed_pointers(&changing_value) != 3 ||
      several(&volatile_value) != 3)
    return 2;
  if (member_name(value) != 3 || instance(value) != 3 ||
      member_type(value) != 3 || expression(value) != 3 || type_of(value) != 3)
    return 3;
  if (variadic(value, 1) != 3 || optional() != 3 || array(values) != 3 ||
      rows((row *)&values) != 3 || function(twice, value) != 3)
    return 4;
  if (space((second_space *)value) != 3 || space((third_space *)value) != 4 ||
      load((int SPACE(1) *)value) != 3)
    return 5;
  if (declared(value) != 3 || *result(value) != 3 || *lambda(value) != 3 ||
      *item().member(value) != 3 || *converted != 3)
    return 6;
  return dependent<int>(value) == 3 && dependent_member<int>(value) == 3 ? 0
                                                                         : 7;
}
