// An extern declaration in a block names a variable of the file, also ahead of
// the variable's first declaration outside of a function.

static int first(void) {
  extern int counter;
  {
    extern int counter;
    counter++;
  }
  return counter;
}

static int second(void) {
  int counter = 10;
  {
    extern int counter, *selected;
    counter += *selected;
  }
  return counter;
}

int counter;
int counter = 1;
int *selected = &counter;

static int third(void) {
  extern int counter;
  extern const char text[];
  extern struct tag { int member; } record;
  return counter + sizeof(record) / sizeof(int) + text[0];
}

const char text[] = "\1b";

static int never_defined(void) {
  extern int unused;
  return sizeof(unused) / sizeof(int);
}

int main(void) {
  if (first() != 2)
    return 1;
  if (second() != 10 || counter != 4)
    return 2;
  if (third() != 6)
    return 3;
  return never_defined() - 1;
}
