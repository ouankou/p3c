/* A bit-field's width follows its declarator, before any GNU attribute. */

typedef unsigned char UCHAR8;

struct Flags {
  UCHAR8 low : 2 __attribute__((packed));
  UCHAR8 high : 1 __attribute__((packed)), rest : 5;
  __attribute__((packed)) unsigned middle : 3;
  unsigned : 0;
  unsigned aligned : 2 __attribute__((aligned(4)));
  unsigned plain : 4;
};

int main(void) {
  struct Flags flags = {0};
  flags.low = 3;
  flags.high = 1;
  flags.middle = 5;
  flags.aligned = 2;
  flags.plain = 9;
  return flags.low + flags.high + flags.middle + flags.aligned + flags.plain -
         20;
}
