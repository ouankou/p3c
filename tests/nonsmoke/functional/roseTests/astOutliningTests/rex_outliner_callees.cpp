// Outlined blocks that call functions through all kinds of expressions

using function = int (*)(int);

struct Table {
  function call;
  function calls[2];
};

struct Counter {
  int value;
  int add(int number) { return value += number; }
  int subtract(int number) { return value -= number; }
};

static int twice(int value) { return 2 * value; }
static int thrice(int value) { return 3 * value; }
static function choose(int index) { return index ? thrice : twice; }

static bool names() {
  function pointer = twice, *to_pointer = &pointer, &alias = pointer;
  int (&name)(int) = thrice;
  int sum = 0;
#pragma rose_outline
  {
    sum += twice(1);
    sum += (thrice)(1);
    sum += (&twice)(1);
    sum += (*thrice)(1);
    sum += (+twice)(1);
    sum += pointer(1);
    sum += (*pointer)(1);
    sum += (*to_pointer)(1);
    sum += alias(1);
    sum += name(1);
    sum += static_cast<function>(thrice)(1);
  }
  return sum == 26;
}

static bool elements() {
  function list[2] = {twice, thrice}, grid[2][2] = {{twice}, {twice, thrice}};
  function *next = list;
  Table one = {twice, {twice, thrice}}, *to_one = &one;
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

static bool members() {
  int (Counter::*member)(int) = &Counter::add;
  int (Counter::*list[2])(int) = {&Counter::add, &Counter::subtract};
  Counter one = {1}, *to_one = &one;
  int index = 1, sum = 0;
#pragma rose_outline
  {
    sum += one.add(1);
    sum += to_one->add(1);
    sum += (one.*member)(1);
    sum += (to_one->*member)(1);
    sum += (one.*list[index])(1);
    sum += (to_one->*list[index])(1);
  }
  return sum == 21 && one.value == 3;
}

static bool operations() {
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

static int calls;
static void call() { ++calls; }

static bool without_variables() {
#pragma rose_outline
  { call(); }
  return calls == 1;
}

int main() {
  return names() && elements() && members() && operations() &&
                 without_variables()
             ? 0
             : 1;
}
