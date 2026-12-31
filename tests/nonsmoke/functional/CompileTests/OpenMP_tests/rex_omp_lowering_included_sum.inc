/* Adds the numbers below `limit` with the operator OP. */
#define SUM_START 1
#if SUM_START > 0
total += SUM_START;
#endif
for (int k = 0; k < limit; ++k)
  total = total OP k;
// The macro stays defined.
