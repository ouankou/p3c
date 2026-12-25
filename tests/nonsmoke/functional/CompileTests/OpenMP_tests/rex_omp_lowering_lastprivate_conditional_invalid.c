int rex_omp_lowering_lastprivate_conditional_invalid(void) {
  int last = -1;
#pragma omp parallel for lastprivate(conditional : last)
  for (int index = 0; index < 40; index++)
    if (index % 7 == 0)
      last = index;
  return last;
}
