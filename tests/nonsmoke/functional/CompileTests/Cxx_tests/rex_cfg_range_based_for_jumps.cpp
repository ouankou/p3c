// break and continue in a range-based for statement jump to that loop, not to
// an enclosing loop, in both directions of the control-flow graph.
int range_based_for_jumps(const int (&values)[4]) {
  int total = 0;
  for (int outer = 0; outer < 2; ++outer) {
    for (int value : values) {
      if (value < 0)
        continue;
      if (value > 100)
        break;
      total += value;
    }
    if (total > 1000)
      break;
  }
  return total;
}
