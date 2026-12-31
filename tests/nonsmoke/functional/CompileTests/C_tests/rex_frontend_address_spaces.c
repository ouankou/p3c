// Address spaces of C types, also those with names
#define SPACE(number) __attribute__((address_space(number)))
#define SAME(a, b) __builtin_types_compatible_p(a, b)

struct item {
  int SPACE(1) * member;
  const SPACE(4) char *name;
};
typedef int SPACE(1) * pointer;
typedef int __attribute__((opencl_global)) * global_pointer;
SPACE(1) int *first(int SPACE(1) * values) { return values; }
int second(pointer values, int index) { return values[index]; }
int third(global_pointer value, int __attribute__((opencl_private)) * other) {
  return *value + *other;
}

_Static_assert(!SAME(pointer, int *), "");
_Static_assert(!SAME(__typeof__(((struct item *)0)->member), int *), "");
_Static_assert(!SAME(__typeof__(((struct item *)0)->name), const char *), "");
_Static_assert(!SAME(global_pointer, int *), "");
_Static_assert(!SAME(__typeof__(first), int *(int *)), "");
_Static_assert(!SAME(__typeof__(second), int(int *, int)), "");
_Static_assert(!SAME(__typeof__(third), int(int *, int *)), "");

int main(void) {
  int values[2] = {3, 4};
  struct item one = {(int SPACE(1) *)values, 0};
  int SPACE(1) *copy = one.member;
  if (*first(copy) != 3 || second(copy, 1) != 4)
    return 1;
  return third((global_pointer)values,
               (int __attribute__((opencl_private)) *)(values + 1)) == 7
             ? 0
             : 2;
}
