// 08 isn't a number: an octal number has no digit 8.
int main(void) {
  int threads = 0;
#pragma omp parallel num_threads(08) reduction(+ : threads)
  threads += 1;
  return threads != 8;
}
