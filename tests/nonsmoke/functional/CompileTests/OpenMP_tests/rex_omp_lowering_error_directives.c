// The compiler shows these messages, and the program doesn't.
int main(void) {
#pragma omp error severity(warning) message("the \"first\" one")
#pragma omp parallel
  {
#pragma omp error at(compilation) severity(warning)
#ifdef REX_GIVE_UP
#pragma omp error message("the last one")
#endif
  }
  return 0;
}
