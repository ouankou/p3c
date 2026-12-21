/* The declarations of a C function need only have compatible types.  An
   unprototyped declaration and a prototype declare the same function, in
   either order, in one declaration or in several, at file or block scope. */

int grouped(), grouped(int);
int reversed(int), reversed();

int block_pairs(void) {
  int paired(), paired(int);
  {
    int nested();
  }
  int nested(int);
  return paired(1) + nested(1);
}

int other_block(void) {
  int paired(int);
  return paired(2);
}

void declares_first(void) { int later(int); }
int later();

int grouped(int x) { return x; }
int reversed(int x) { return x; }
int paired(int x) { return x; }
int nested(int x) { return x; }
int later(int x) { return x; }

int main(void) {
  return grouped(0) + reversed(0) + block_pairs() + other_block() + later(0) -
         4;
}
