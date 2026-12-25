int rex_omp_lowering_reduction_inscan_invalid(int *sums) {
  int sum = 0;
#pragma omp parallel for reduction(inscan, + : sum)
  for (int index = 0; index < 8; index++) {
    sum += index;
#pragma omp scan inclusive(sum)
    sums[index] = sum;
  }
  return sum;
}
