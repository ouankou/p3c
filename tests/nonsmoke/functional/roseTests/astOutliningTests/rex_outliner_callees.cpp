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

static int apply(function call, int value) { return call(value); }
static int apply_name(int (&call)(int), int value) { return call(value); }
static int apply_member(Counter &object, int (Counter::*member)(int),
                        int value) {
  return (object.*member)(value);
}
template <typename T> static T apply_template(T (*call)(T), T value) {
  return call(value);
}
static void set(int (*call)(int), int &result) { result = call(2); }
static void fill(int (&values)[2], int (*rows)[2]) {
  values[1] = 5;
  rows[1][0] = 7;
}

// The parameters are functions and arrays.
static bool parameters() {
  Counter one = {1};
  int values[2] = {}, rows[2][2] = {};
  int result = 0, sum = 0;
#pragma rose_outline
  {
    sum += apply(twice, 1);
    sum += apply_name(thrice, 1);
    sum += apply_member(one, &Counter::add, 1);
    sum += apply_template(twice, 1);
    set(thrice, result);
    fill(values, rows);
  }
  return sum == 9 && one.value == 2 && result == 6 && values[1] == 5 &&
         rows[1][0] == 7;
}

struct Sum {
  int value;
  explicit Sum(int start) : value(start) {}
  int operator()(int &number) { return value += number++; }
};

template <typename Callable> struct Holder {
  Callable call;
};

// Only an instance knows which functions these are.
template <typename Callable, typename Number>
static bool objects(Callable object, Number number) {
  Callable list[2] = {Callable(1), Callable(2)}, *pointer = &object;
  Holder<Callable> holder = {Callable(0)};
  int sum = 0;
#pragma rose_outline
  {
    auto add = [&sum](Number value) { sum += value; };
    auto next = [](Number &value) { ++value; };
    add(object(number));
    add((*pointer)(number));
    add(list[1](number));
    add(Callable(3)(number));
    add(Sum(number)(number));
    add([](Number value) { return 2 * value; }(number));
    next(number);
    add(holder.call(number));
  }
  return sum == 45 && number == 8 && object.value == 3 && list[1].value == 5 &&
         holder.call.value == 7;
}

template <typename Callable> static bool parameter(Callable call) {
  int sum = 0;
#pragma rose_outline
  { sum += call(1) + (*call)(2); }
  return sum == 6;
}

static bool templates() { return objects(Sum(0), 1) && parameter(twice); }

static int calls;
static void call() { ++calls; }

static bool without_variables() {
#pragma rose_outline
  { call(); }
  return calls == 1;
}

int main() {
  return names() && elements() && members() && operations() && parameters() &&
                 templates() && without_variables()
             ? 0
             : 1;
}
