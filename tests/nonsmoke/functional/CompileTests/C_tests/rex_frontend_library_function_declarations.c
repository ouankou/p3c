/* Declarations of library functions. Clang declares such a function
   implicitly ahead of its first declaration in the source, and gives it
   attributes that the source does not have. */
double sqrt(), fabs(), pow();
int abs(int), limit = 100;
extern int puts(const char *), printf(const char *, ...);

/* In a block, as the first declaration */
double in_a_block(double x) {
  double sin(double);
  extern double cos(double), log();
  return sin(x) + cos(x) + log(x) + sqrt(x) + fabs(x) + pow(x, 2.0);
}

/* After another declaration */
int again(int x) {
  int abs(int), value = abs(x);
  {
    int abs(int);
    value += abs(-x);
  }
  return value + limit;
}

/* With pointers and arrays in the same declaration */
int with_objects(void) {
  char *getenv(), *strchr(const char *, int), text[] = "a", *found;
  found = strchr(text, 'a');
  return found != getenv("a");
}

/* A function that the source declares */
int twice(int x) { return 2 * x; }
int twice(int), thrice(int);
int own_functions(void) {
  int twice(int), thrice(int);
  return twice(1) + thrice(2);
}
int thrice(int x) { return 3 * x; }

/* An attribute that the source has */
double floor(double) __attribute__((const));
int square(int) __attribute__((const)), cube(int) __attribute__((const));

int main(void) {
  puts("start");
  printf("%d %d %d\n", again(-2), with_objects(), own_functions());
  return in_a_block(1.0) > 0 ? 0 : 1;
}
