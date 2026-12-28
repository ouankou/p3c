/* Structures and enumerations that a typedef, variable or member defines as its
   type.  The test also puts them into a system header, and main() uses them
   without the declaration that defines them. */
typedef struct pair {
  int a, b;
} pair_type, *pair_pointer;
typedef enum { red = 3, blue } color;
typedef enum tone { low = 5, high } tone_type;
struct late {
  int z;
} later, latest;
enum mode { off = 7, on } modes, *more_modes;
struct holder {
  struct held {
    int q;
    struct deep {
      int d;
    } deep;
  } held;
  enum state { idle = 11, busy } state;
};
typedef struct tree {
  struct tree *left;
  struct leaf {
    int value;
  } leaves[2];
} *forest;

int main(void) {
  struct pair p = {1, 2};
  struct late l = {3};
  struct deep d = {4};
  struct held h = {5, {6}};
  struct leaf leaf = {7};
  if (p.b + l.z + d.d + h.deep.d + leaf.value != 2 + 3 + 4 + 6 + 7)
    return 1;
  return blue + high + on + busy == 4 + 6 + 8 + 12 ? 0 : 2;
}
