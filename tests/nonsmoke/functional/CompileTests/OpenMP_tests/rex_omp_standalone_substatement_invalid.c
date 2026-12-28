void function(int n) {
  if (n)
#pragma omp taskwait
    n++;
  for (;;)
#pragma omp target update to(n) if (n > 1)
    n++;
  if (n)
    n--;
  else
#pragma omp flush
    n++;
label:
#pragma omp barrier
  n++;
#pragma omp taskyield
}
