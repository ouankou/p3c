
void foobar() {
  int ii;
  int *array;
  for (int i = 0; i < 42; i++) {
    int k;
    /**********************************************/
#define MACRO(n) (array[(n)])
    /* comment comment comment */
    k = ii;
    if (k >= 42) {
      int m;
      m = MACRO(k);
    }
  }
}
