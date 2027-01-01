// Each file that includes this has its own objects.
#ifndef REX_OUTLINER_SEPARATE_OBJECTS_H
#define REX_OUTLINER_SEPARATE_OBJECTS_H

static int calls = 0;
static const int limit = 5;
static const int sizes[] = {1, 2, 3};
static const char *const label = "label";
static const int *const place = &limit;

static int record(int count) {
  calls += count;
  return calls;
}

static inline int sum(const int *values, int count) {
  int result = 0;
  for (int i = 0; i < count; ++i)
    result += values[i];
  return result;
}

#endif
