// #embed stands for the bytes of a file as integers.  Clang has a string, one
// expression for all of them, or single integers in its AST, depending on the
// place.  The file has the bytes 97, 98, 195 and 10.
#define DATA "rex_frontend_embed.bin"

static const unsigned char only[] = {
#embed "rex_frontend_embed.bin"
};
static const unsigned char larger[6] = {
#embed DATA
};
static const unsigned char part[] = {
#embed DATA limit(2) prefix(1, ) suffix(, 0)
};
static const int numbers[] = {
#embed DATA
};
static const double fractions[] = {
    0.5,
#embed DATA
};
static const unsigned char designated[] = {[2] =
#embed DATA
};
static const int none[] = {
#embed DATA limit(0) if_empty(9)
};

struct item {
  int count;
  unsigned char bytes[4];
};
static const struct item nested = {4,
                                   {
#embed DATA
                                   }};
static const struct item flat = {
    4,
#embed DATA
};

static int sum(int a, int b, int c, int d) { return a + b + c + d; }

static int arguments(void) {
  return sum(
#embed DATA
  );
}

static int first(void) {
  int result =
#embed DATA limit(1)
      ;
  return result;
}

static int literal(void) {
  return ((unsigned char[]){
#embed DATA
  })[2];
}

int main(void) {
  if (sizeof(only) != 4 || only[2] != 195 || only[3] != 10)
    return 1;
  if (larger[2] != 195 || larger[4] != 0)
    return 2;
  if (sizeof(part) != 4 || part[0] != 1 || part[2] != 98 || part[3] != 0)
    return 3;
  if (sizeof(numbers) != 4 * sizeof(int) || numbers[2] != 195)
    return 4;
  if (fractions[0] != 0.5 || fractions[3] != 195)
    return 5;
  if (sizeof(designated) != 6 || designated[1] != 0 || designated[4] != 195)
    return 6;
  if (sizeof(none) != sizeof(int) || none[0] != 9)
    return 7;
  if (nested.bytes[2] != 195 || flat.count != 4 || flat.bytes[2] != 195)
    return 8;
  if (arguments() != 97 + 98 + 195 + 10 || first() != 97 || literal() != 195)
    return 9;
  return 0;
}
