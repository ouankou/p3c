// The region calls the second function, and the program returns 0.
int value(void) { return 1; }

#pragma omp begin declare variant match(construct = {parallel})
int value(void) { return 0; }
#pragma omp end declare variant

int main(void) {
  int result;
#pragma omp parallel num_threads(1)
  result = value();
  return result;
}
