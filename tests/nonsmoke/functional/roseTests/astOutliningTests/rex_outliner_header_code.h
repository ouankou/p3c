#ifndef REX_OUTLINER_HEADER_CODE_H
#define REX_OUTLINER_HEADER_CODE_H

inline int counter = 0;

extern const int limit;
auto next() {
  static int calls = 0;
  return ++calls;
}

inline int work(int n) {
  int sum = 0;
#pragma rose_outline
  {
    counter++; // counts the calls
    int twice = 0;
#ifdef REX_UNDEFINED
    twice = 100;
#endif
    for (int i = 0; i < n; i++)
      twice += 2 * i;
    if (twice > 3) {
      counter += 10;
    }
    sum = twice;
  }
  return sum;
}

struct box {
  int size;
  int grow(int by) {
#pragma rose_outline
    {
      size += by;
      counter++;
    }
    return size;
  }
};

#endif
