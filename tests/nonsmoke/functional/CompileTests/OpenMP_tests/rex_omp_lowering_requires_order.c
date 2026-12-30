// An atomic construct without a memory order gets the default one, as far as
// it reads or writes.
#pragma omp requires atomic_default_mem_order(acq_rel)

int main(void) {
  int count = 0, last = 0;
#pragma omp target map(tofrom : count, last)
  {
#pragma omp atomic
    count += 1;
#pragma omp atomic write
    last = 2;
#pragma omp atomic update relaxed
    count += 1;
  }
  return count + last;
}
