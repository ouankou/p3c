/* A declarator that takes its function type from a typedef or typeof can
   write its name in parentheses, as a guard against a function-like macro
   of the same name. */

typedef int Unary(int);

Unary(twice);
Unary(guarded);
__typeof__(twice)(thrice);

#define guarded(x) ((x) + 100)

int twice(int x) { return x * 2; }
int(guarded)(int x) { return x - 1; }
int thrice(int x) { return x * 3; }

int main(void) {
  Unary(*table[3]) = {twice, (guarded), thrice};
  return table[0](1) + table[1](3) + table[2](1) + (guarded)(1) - 7;
}
