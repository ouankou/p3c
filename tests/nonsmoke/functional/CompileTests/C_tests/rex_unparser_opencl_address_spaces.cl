__constant int rex_table[2] = {1, 2};

int rex_sum(__private int *first, __generic int *second) {
  return *first + *second;
}

__kernel void rex_run(__global int *output, __local int *scratch, int number) {
  int value = number;
  __private int other = 2;
  __local int shared;
  __local int *__private pointer = &shared;
  __global int *__local saved;
  saved = output;
  int *anywhere = &value;
  *pointer = 1;
  output[0] = rex_sum(&other, anywhere) + scratch[0] + rex_table[1] + *saved;
}
