// The type that __typeof_unqual__ names has no qualifiers.
const int constant = 3;
const volatile long both = 4;
int *const pointer = 0;
typedef const int alias;
int array[4];
typedef int vector __attribute__((vector_size(4 * sizeof(int))));
typedef const vector constant_vector;
constant_vector ones = {1, 1, 1, 1};
typedef const int triple[3];
const volatile int matrix[2][2] = {{17, 18}, {19, 20}};

__typeof__(constant) same = 5;
__typeof_unqual__(constant) plain = 6;
__typeof_unqual__(const volatile long) type = 7;
__typeof_unqual__(alias) aliased = 8;
__typeof_unqual__(pointer) moving, *address = &moving;
__typeof__(int *) first, second;
__typeof__(__typeof__(constant)) twice = 9;
__typeof__(array) copied = {10, 11, 12, 13};
__typeof_unqual__(ones) sum;
__typeof_unqual__(triple) values = {21, 22, 23};
__typeof_unqual__(matrix) cells;
struct holder {
  __typeof_unqual__(both) member;
  __typeof__(int (*)(int)) function;
};

static __typeof_unqual__(alias) next(__typeof_unqual__(constant) value) {
  value++;
  return value;
}

int main(void) {
  __typeof_unqual__(__typeof__(constant)) local = 14;
  struct holder object = {15, next};
  int number = 16;
  plain++;
  type++;
  aliased++;
  local++;
  object.member++;
  moving = &number;
  first = second = *address;
  sum = ones + ones;
  sum[3]++;
  values[1]++;
  cells[1][0] = matrix[1][0];
  cells[1][0]++;
  return same == 5 && plain == 7 && type == 8 && aliased == 9 && local == 15 &&
                 object.member == 16 && object.function(1) == 2 &&
                 *first == 16 && twice == 9 && copied[3] == 13 &&
                 sizeof(__typeof_unqual__(both)) == sizeof(long) &&
                 sizeof sum == 4 * sizeof(int) && sum[2] == 2 && sum[3] == 3 &&
                 values[1] == 23 && cells[1][0] == 20 &&
                 sizeof cells == 4 * sizeof(int)
             ? 0
             : 1;
}
