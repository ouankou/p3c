// The end of a statement can be a macro call, and its semicolon can be a part
// of the macro.
#define MAXIMUM(a, b)                                                          \
  ({                                                                           \
    int first = (a), second = (b);                                             \
    first > second ? first : second;                                           \
  })
#define ASSIGN(a, b) a = b
#define ASSIGN_STATEMENT(a, b) a = b;
#define SUM(limit)                                                             \
  for (int i = 0, step = 1; i < limit; i += step)                              \
    sum += i;
#define BARRIER asm volatile("" : : : "memory")

asm("");
asm("");
;

int main(void) {
  int value = MAXIMUM(3, 1);
  int sum = 0;
  value = 1 + MAXIMUM(value, 2) + MAXIMUM(3, 1);
  if (value != 7)
    return 1;
  ASSIGN(value, 1);
  ASSIGN_STATEMENT(value, 2)
  ASSIGN_STATEMENT(value, value + 1);
  if (value)
    ASSIGN(value, 4);
  else
    ASSIGN_STATEMENT(value, 5)
  BARRIER;
  SUM(4)
  SUM(3);
  do
    ASSIGN(sum, sum - 1);
  while (sum > 5);
  goto end;
end:
  for (int i = 0; i < 2; ++i)
    ASSIGN(value, value + i);
  return MAXIMUM(value + sum - 10, 0);
}
