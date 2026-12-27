/* The extension __auto_type deduces the type of a variable.  C has no auto
   with that meaning before C23. */

#define maximum(a, b)                                                          \
  ({                                                                           \
    __auto_type first = (a);                                                   \
    __auto_type second = (b);                                                  \
    first > second ? first : second;                                           \
  })

struct pair {
  int first;
  long second;
};

int main(void) {
  int numbers[3] = {1, 2, 3};
  struct pair pair = {1, 2};
  __auto_type large = 3L;
  __auto_type real = 1.5;
  const __auto_type constant = 4;
  __auto_type pointer = &numbers[1];
  __auto_type copy = pair;
  static __auto_type kept = 5;
  _Static_assert(sizeof(large) == sizeof(long), "long");
  _Static_assert(sizeof(real) == sizeof(double), "double");
  _Static_assert(sizeof(copy) == sizeof(struct pair), "structure");
  for (__auto_type i = 0; i < 3; ++i)
    large += numbers[i];
  return (int)(large + (long)(real * 2) + constant + *pointer + copy.second +
               kept + maximum(1, 2) + maximum(3.5, 0.5) + maximum(1L, 0)) -
         31;
}
