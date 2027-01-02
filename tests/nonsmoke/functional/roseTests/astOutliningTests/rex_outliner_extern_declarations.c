// Variables and functions of the file that blocks declare
struct item {
  int size;
};

int first = 1;
int numbers[3] = {1, 2, 3};
static int hidden = 4;
static int next(int n) { return n + 1; }

// Declared in the region
static int inside(int n) {
  int sum = 0;
#pragma rose_outline
  {
    extern int first, last;
    extern int after[], numbers[3], table[][2];
    extern struct item object;
    int twice(int), half(int n);
    int (*call)(int) = twice;
    last += n;
    object.size++;
    sum = first + last + after[1] + numbers[2] + table[1][0] + object.size +
          call(half(n));
  }
  return sum;
}

// Declared in front of the region
static int around(int n) {
  extern int first, last;
  extern int after[], numbers[3], later[3];
  extern struct item object;
  extern int (*function)(int);
  int twice(int);
  int sum = 0;
#pragma rose_outline
  {
    int (*whole)[3] = &later;
    numbers[0]++;
    last += n;
    sum = first + last + after[2] + numbers[0] + later[1] + object.size;
    sum += sizeof(later) / sizeof(later[0]) + sizeof(numbers) / sizeof(int) +
           (*whole)[2] + function(n) + twice(n);
  }
  return sum + last;
}

// Declared in both, in several regions
static int again(int n) {
  extern int last;
  int sum = last;
#pragma rose_outline
  {
    extern int last, hidden;
    last = hidden + n;
  }
#pragma rose_outline
  for (int i = 0; i < 2; i++) {
    int next(int);
    extern int last;
    {
      int last = 100;
      sum += last;
    }
    sum += next(last);
  }
  return sum;
}

// Typedefs of the function can name the types
int first_declaration(int n) {
  typedef int Number;
  typedef Number Call(Number);
  Number plain(Number);
  Call *call = plain;
  return call(n);
}

int plain(int n) { return n + 3; }

static int named(int n) {
  typedef int Number;
  typedef Number Call(Number);
  extern Number first;
  Number twice(Number);
  Call half;
  int sum = first;
#pragma rose_outline
  {
    typedef const Number Numbers[3];
    extern Numbers constants;
    extern Call *function;
    Number plain(Number);
    sum += twice(n) + half(n) + constants[1] + function(n) + plain(n);
  }
  return sum;
}

int last = 2;
int after[3] = {10, 20, 30};
int later[3] = {4, 5, 6};
int table[2][2] = {{1, 2}, {3, 4}};
struct item object = {7};
int twice(int n) { return 2 * n; }
int half(int n) { return n / 2; }
int (*function)(int) = next;
const int constants[3] = {7, 8, 9};

int main(void) {
  if (inside(4) != 1 + 6 + 20 + 3 + 3 + 8 + 4)
    return 1;
  if (around(1) != 1 + 7 + 30 + 2 + 5 + 8 + 3 + 3 + 6 + 2 + 2 + 7)
    return 2;
  if (again(5) != 7 + 200 + 20 || last != 9)
    return 3;
  return named(4) == 1 + 8 + 2 + 8 + 5 + 7 && first_declaration(1) == 4 ? 0 : 4;
}
