void tiles(void) {
#pragma acc parallel tile(2)
  {
  }
}
