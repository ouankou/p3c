// Declarations keep the names of their symbols.
#define SYMBOL(name) __asm__(#name)

int target __asm__("rex_symbol") = 3;
extern int plain __asm__("rex_symbol");
extern "C" int with_linkage __asm__("rex_symbol");
extern "C" {
extern int in_block __asm__("rex_symbol");
int answer() __asm__("rex_answer");
}
extern "C" int with_attribute [[gnu::unused]] __asm__("rex_symbol");

namespace library {
extern int member SYMBOL(rex_symbol), (*function)() __asm__("rex_function");
int (*function)() = answer;

struct record {
  static int counter __asm__("rex_counter");
  int value() const __asm__("rex_value");
};
int record::counter = 5;
int record::value() const { return counter; }

template <class T> struct holder {
  static T object;
};
template <> int holder<int>::object __asm__("rex_object") = 6;
} // namespace library

extern int counter SYMBOL(rex_counter), object SYMBOL(rex_object);
int answer() { return 4; }

int main() {
  target = 7;
  if (plain != 7 || with_linkage != 7 || in_block != 7 || with_attribute != 7)
    return 1;
  if (library::member != 7 || library::function() != 4)
    return 2;
  if (counter != 5 || library::record().value() != 5)
    return 3;
#ifdef __x86_64__
  register int value __asm__("ecx") = 8;
  int copy;
  __asm__("movl %%ecx, %0" : "=r"(copy) : "r"(value));
  if (copy != 8)
    return 4;
#endif
  return object - 6;
}
