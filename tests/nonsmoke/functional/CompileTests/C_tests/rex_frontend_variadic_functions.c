/* Functions with the same type share it, also with a builtin function that has
   no source.  The ellipsis still belongs to each declaration. */
#include <stdarg.h>

static int used_first(void) {
  char text[8];
  return __builtin_sprintf(text, "%d", 12) + __builtin_printf("");
}

/* The same types as the builtin functions */
int print(const char *format, ...);
int print_to(char *text, const char *format, ...);

int sum(int count, ...);
int last(int count, /* any number */ ...);
int (*selected)(int, ...) = sum;

int sum(int count, ...) {
  va_list arguments;
  int result = 0;
  va_start(arguments, count);
  while (count-- > 0)
    result += va_arg(arguments, int);
  va_end(arguments);
  return result;
}

int last(int count, ...) { return count; }

int print(const char *format, ...) { return format[0]; }

int print_to(char *text, const char *format, ...) {
  text[0] = format[0];
  return 1;
}

int main(void) {
  char text[2];
  return used_first() - 2 + sum(2, 3, 4) - 7 + last(1, 2) - 1 +
         selected(1, 5) - 5 + print("a", 1) - 'a' + print_to(text, "b", 1) -
         1 + text[0] - 'b';
}
