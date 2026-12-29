/* A declaration in a block hides the name of an outer variable only behind
   itself.  In C no qualifier could name that variable. */
int use(int, ...);

int size = 1, other = 2;
int table[4];

void later(int n) {
  use(size);
  int size = n;
  use(size);
}

void inGroup(int n) {
  int first = size, size = n;
  use(first, size, other);
  int last = other + sizeof(other), other = last;
}

void inBlocks(int n) {
  for (int i = size; i < size; ++i) {
    if (table[i] > size) {
      use(size);
      float size = n;
      use((int)size);
    }
    use(size);
    int size = i;
  }
  use(size);
  char *size = 0;
}

void declaredAgain(int size) {
  {
    extern int size, table[];
    use(size, table[0]);
  }
  {
    use(size);
    extern int size;
    use(size);
  }
}

void otherKinds(int n) {
  use(size, other);
  typedef float size;
  typedef int other;
  use((size)n, (other)n);
  goto table;
table:
  use(table[n]);
  struct table {
    int member;
  } value = {n};
  use(table[n], value.member);
  enum { table };
  use(table);
}

void statementExpressions(int n) {
  int first = ({
    int before = size;
    int size = n;
    before + size;
  });
  int size = first;
  use(size);
}
