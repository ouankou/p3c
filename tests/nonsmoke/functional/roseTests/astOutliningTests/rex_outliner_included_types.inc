/* Types for the region that includes this file */
#define TYPES_FACTOR 5
struct Pair {
  int a, b;
};
typedef struct {
  struct Pair pair;
} Holder;
enum Color { red = 1, green };
