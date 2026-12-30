int main(void) {
  const char *text = "computed";
#pragma omp error severity(warning) message(text)
  return 0;
}
