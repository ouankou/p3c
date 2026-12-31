// Outlined blocks that call functions through all kinds of expressions

typedef int (*function)(int);

typedef struct {
  function call;
  function calls[2];
} table;

static int twice(int value) { return 2 * value; }
static int thrice(int value) { return 3 * value; }
static function choose(int index) { return index ? thrice : twice; }

static int names(void) {
  function pointer = twice, *to_pointer = &pointer;
  int sum = 0;
#pragma rose_outline
  {
    sum += twice(1);
    sum += (thrice)(1);
    sum += (&twice)(1);
    sum += (*thrice)(1);
    sum += pointer(1);
    sum += (*pointer)(1);
    sum += (*to_pointer)(1);
    sum += ((int (*)(int))thrice)(1);
  }
  return sum == 19;
}

static int elements(void) {
  function list[2] = {twice, thrice}, grid[2][2] = {{twice}, {twice, thrice}};
  function *next = list;
  table one = {twice, {twice, thrice}}, *to_one = &one;
  int index = 1, sum = 0;
#pragma rose_outline
  {
    sum += list[index](1);
    sum += index[list](1);
    sum += grid[1][index](1);
    sum += (*next++)(1);
    sum += (*next)(1);
    sum += one.call(1);
    sum += one.calls[1](1);
    sum += to_one->call(1);
    sum += to_one->calls[index](1);
  }
  return sum == 24 && next == list + 1;
}

static int operations(void) {
  function first = twice, second = thrice, assigned = twice;
  int index = 1, sum = 0;
#pragma rose_outline
  {
    sum += choose(index)(1);
    sum += (index ? first : second)(1);
    sum += (index ? twice : thrice)(1);
    sum += (index++, second)(1);
    sum += (assigned = thrice)(1);
  }
  return sum == 13 && index == 2 && assigned == thrice;
}

static int apply(function call, int value) { return call(value); }
static void set(int (**call)(int), int *result) { *result = (*call)(2); }
static void fill(int values[][2], int value) { values[1][0] = value; }
static void change(void (*call)(int[][2], int), int (*values)[2]) {
  call(values, 7);
}

// The parameters are functions and arrays.
static int parameters(void) {
  function pointer = thrice;
  int first[2][2] = {{0}}, second[2][2] = {{0}};
  int result = 0, sum = 0;
#pragma rose_outline
  {
    sum += apply(twice, 1);
    sum += apply(pointer, 1);
    set(&pointer, &result);
    fill(first, 5);
    change(fill, second);
  }
  return sum == 5 && result == 6 && first[1][0] == 5 && second[1][0] == 7;
}

int main(void) {
  return names() && elements() && operations() && parameters() ? 0 : 1;
}
