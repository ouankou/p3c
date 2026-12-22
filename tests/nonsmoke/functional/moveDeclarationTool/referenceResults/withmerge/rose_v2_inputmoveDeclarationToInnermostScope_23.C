
void foobar() {
  int ii;
  int *array;
  for (int i = 0; i < 42; i++) {
    /**********************************************/
#define MACRO(n) (array[(n)])
    /* comment comment comment */
    int k = ii;
    if (k >= 42) {
      int m = MACRO(k);
    }
  }
}
