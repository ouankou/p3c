// A bit-field's width follows its declarator, before any default member
// initializer and any attribute.

struct Flags {
  int assigned : 3 = 1;
  int braced : 4 {2};
  int marked [[maybe_unused]] : 2;
  unsigned plain : 5;
};

int main() {
  Flags flags;
  flags.marked = 1;
  flags.plain = 4;
  return flags.assigned + flags.braced + flags.marked + flags.plain - 8;
}
