// Each file that includes this header has a function and a constant of its own.
#ifndef REX_OUTLINER_HEADER_ADDRESS_H
#define REX_OUTLINER_HEADER_ADDRESS_H

static int after(int n) { return n + 1; }

static const int limit = 4;

struct operation {
  int (*function)(int);
  const int *limit;
};

inline operation find_operation() { return {after, &limit}; }

#endif
