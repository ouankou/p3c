/* A function first declared in a comma-separated declaration, beside a
   variable or another function, can be defined later: that earlier
   declaration belongs to its completed declaration group. */

int counter, next_value(void);
static int helper(void), checked(int);
extern int (*hook)(void), run_hook(void);
double ratio = 2.0, scaled(double);

int next_value(void) { return ++counter; }
static int helper(void) { return checked(1); }
static int checked(int value) { return value - 1; }
int (*hook)(void) = 0;
int run_hook(void) { return hook != 0 ? hook() : helper(); }
double scaled(double value) { return value * ratio; }

int main(void) {
  int block_defined_later(void), second = 2;
  return next_value() + run_hook() + (int)scaled(1.0) - 3 +
         block_defined_later() - second;
}

int block_defined_later(void) { return 2; }
