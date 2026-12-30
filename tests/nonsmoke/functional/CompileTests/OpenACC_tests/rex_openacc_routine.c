/* The directive describes the function behind it or the one that it names. */
#pragma acc routine seq
int twice(int n) { return 2 * n; }

int thrice(int n);
#pragma acc routine(thrice) seq

#pragma acc routine gang
int fill(int *list, int count);

int main(void) {
  int first = 1;
  int add(int a, int b);
#pragma acc routine(add) vector
#pragma acc parallel copy(first)
  {
    first = twice(thrice(first));
  }
  return first;
}
