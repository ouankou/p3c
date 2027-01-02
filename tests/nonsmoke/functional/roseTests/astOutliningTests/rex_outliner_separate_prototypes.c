/* The outlined function gets a file of its own, which needs the definitions of
   the static functions. Only the first declaration has to have the keyword. */
static int plain(int n);
static int counter(void);
static int grouped(int n), last(int n);
static int repeated(int n);
int repeated(int n);
int external(int n);

int plain(int n) { return n + 1; }
int counter(void) {
  static int calls = 0;
  return ++calls;
}

int calls(int n) {
  int sum = 0;
#pragma rose_outline
  {
    sum += plain(n) + counter() * 100;
    sum += grouped(n) + last(n) + repeated(n) + external(n);
  }
  return sum;
}

int grouped(int n) { return n + 2; }
int last(int n) { return n + grouped(1); }
int repeated(int n) { return n + 4; }
int external(int n) { return n + 5; }

int main(void) {
  return calls(10) == 165 && counter() == 2 && calls(0) == 315 ? 0 : 1;
}
