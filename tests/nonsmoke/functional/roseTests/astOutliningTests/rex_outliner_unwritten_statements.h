#ifndef REX_OUTLINER_UNWRITTEN_STATEMENTS_H
#define REX_OUTLINER_UNWRITTEN_STATEMENTS_H

template <class T> struct Numbers {
  T values[3];
  T *begin() { return values; }
  T *end() { return values + 3; }
};

inline int inHeader(Numbers<int> &numbers) {
  int sum = 0;
#pragma rose_outline
  {
    for (int number : numbers)
      sum += number;
    try {
      if (sum == 6)
        throw sum;
    } catch (int value) {
      sum += value;
    }
  }
  return sum;
}

#endif
