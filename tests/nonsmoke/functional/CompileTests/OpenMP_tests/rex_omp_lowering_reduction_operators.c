#include <stdio.h>
/* Every reduction operator starts from its own identity and combines the
   values of the threads in its own way. */
int main(void) {
  int values[8] = {12, 7, 29, 14, 5, 31, 9, 22};
  int difference = 100, bits = 30, any = 0, all = 1, exclusive = 5, some = 64;
  long long product = 2;
#pragma omp parallel for reduction(- : difference) reduction(& : bits)         \
    reduction(|| : any) reduction(&& : all) reduction(^ : exclusive)           \
    reduction(| : some) reduction(* : product)
  for (int i = 0; i < 8; i++) {
    difference -= values[i];
    bits &= values[i] | 6;
    any = any || values[i] == 5;
    all = all && values[i] > 4;
    exclusive ^= values[i];
    some |= values[i];
    product *= values[i];
  }
  printf("%d %d %d %d %d %d %lld\n", difference, bits, any, all, exclusive, some,
         product);
  return 0;
}
