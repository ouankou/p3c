// Declarations that end with the name of a symbol or with a macro, and
// variables with the storage class register
#include "rex_frontend_symbol_labels.h"

int first = 1;
int second = 2;
int target = 3;
int answer(void) { return 4; }
int square(int value) { return value * value; }
int one(void) { return 1; }
int two(void) { return 2; }
int three(void) { return 3; }
int four(void) { return 4; }
int add(register int a, register int b) { return a + b; }

static int count(void) {
  static int counter __asm__("rex_counter");
  return ++counter;
}

int main(void) {
  register int sum = 0, value = 5;
  for (register int i = 0; i < 3; ++i)
    sum = add(sum, i);
#ifdef __x86_64__
  // The assembler code names the registers.
  register int source __asm__("ecx") = 6;
  register int copy __asm__("r8");
  int result;
  __asm__("leal (%%rcx), %0" : "=r"(copy) : "r"(source));
  __asm__("movl %%r8d, %0" : "=r"(result) : "r"(copy));
  if (result != 6)
    return 1;
#endif
  target = 7;
  if (plain != 7 || by_macro != 7 || two_strings != 7 || prefixed != 7)
    return 2;
  if (first != 1 || second != 2 || same_answer() != 4)
    return 3;
  if (count() != 1 || count() != 2 || square(3) != 9)
    return 4;
  if (one() + two() + three() + four() != 10)
    return 5;
  return sum + value - 8;
}
