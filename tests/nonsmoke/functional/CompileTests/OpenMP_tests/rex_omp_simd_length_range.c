// The number of iterations that are left has to be right for every start and
// bound.  Near the end of the range of the index, `index + 15` wraps around, so
// a loop without iterations would start.
float values[64];

void rex_double(unsigned first, unsigned end) {
#pragma omp simd
  for (unsigned index = first; index < end; index++)
    values[index] = values[index] + values[index];
}
