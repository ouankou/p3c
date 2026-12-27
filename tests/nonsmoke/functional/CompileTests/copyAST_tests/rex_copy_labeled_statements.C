// The statement of a label is copied with everything that it declares.
struct counter {
  int value;
  int next() {
  again: {
    int step = 1;
    value += step;
    if (value < 3)
      goto again;
  }
    return value;
  }
};

template <typename T> T repeat(T value) {
restart:
  while (T rest = value % 5) {
    struct part {
      T size;
    } piece = {rest};
    value -= piece.size;
    goto restart;
  }
  return value;
}

int main() {
  int total = 0;
more: {
  enum { limit = 20 };
  typedef int number;
  number i = total;
  extern int function(int);
  if ((total = i + 7) < limit)
    goto more;
}
loop:
  for (int i = 0, *p = &i; i < 3; ++*p) {
    switch (int kind = i % 2) {
    inner:
    case 0:
      total += kind;
      break;
    default:
    last:
      do {
        int j = kind;
        total += j;
      } while (total < 0);
    }
  }
  if (total < 30)
    goto loop;
once:
  try {
    int thrown = 2;
    throw thrown;
  } catch (int caught) {
    total += caught;
  }
  counter c = {0};
  return total + c.next() + repeat(12) > 0 ? 0 : 1;
}
