/* Integers with an exact number of bits, and their literals */

typedef _BitInt(24) sample;

struct packed {
  unsigned _BitInt(12) first;
  _BitInt(65) second;
  _BitInt(8) field : 3;
};

static unsigned _BitInt(4) wrap(unsigned _BitInt(4) x) { return x + 1uwb; }

/* Some targets have at most 128 bits. */
#if __BITINT_MAXWIDTH__ >= 200
static _BitInt(200) widen(sample x) { return x; }
#else
static _BitInt(128) widen(sample x) { return x; }
#endif

int main(void) {
  _BitInt(8 * 4) word = -5;
  signed _BitInt(17) odd = 3wb;
  _BitInt(7) unsigned reversed = 100;
  _BitInt(128) numbers[2] = {1wb, 0x7fffffffffffffffffffffffffffffffwb};
  struct packed packed = {4095, -1, 2};
  sample copy = (sample)word;
  const _BitInt(3) small = 3wb;
  unsigned _BitInt(65) *pointer = &(unsigned _BitInt(65)){7};
  _Static_assert(sizeof(_BitInt(24)) == 4, "size");
  _Static_assert(_Generic(3wb, _BitInt(3): 1, default: 0), "literal");
  _Static_assert(_Generic(3uwb, unsigned _BitInt(2): 1, default: 0), "literal");
  _Static_assert(_Generic(small + small, _BitInt(3): 1, default: 0), "sum");
  packed.first += 1;
  return (int)(word + odd + 2) + (reversed != 100) + (int)packed.first +
         (int)packed.second + 1 + wrap(15) + (int)widen(copy) + 5 +
         (numbers[1] < numbers[0]) + packed.field - 2 + (int)*pointer - 7;
}
