/* The parts of a conditional inside of a statement keep their places, so that
   the written program is right with and without SHORT. */

#ifdef SHORT
#define RESULT(with, without) (with)
#else
#define RESULT(with, without) (without)
#endif

int add(int a, int b) { return a + b; }

int loops(void) {
  int total = 0;
  for (int k = 0;
#ifdef SHORT
       k < 3;
#else
       k < 5;
#endif
       ++k)
    total++;
  for (
#ifdef SHORT
      int k = 2;
#else
      int k = 1;
#endif
      k < 5; ++k)
    total++;
  for (int k = 0; k < 6;
#ifdef SHORT
       ++k
#else
       k += 2
#endif
  )
    total++;
  while (total
#ifdef SHORT
         > 3
#else
         > 4
#endif
  )
    total--;
  do {
    total++;
  } while (total
#if defined(SHORT)
           < 8
#elif defined(LONG)
           < 9
#else
           < 10
#endif
  );
  return total;
}

int branches(int value) {
  if (
#ifdef SHORT
      value == 3
#else
      value == 4
#endif
  )
    value = 0;
  switch (value
#ifdef SHORT
          + 1
#endif
  ) {
  case 3:
    value = 7;
  }
  return value
#ifndef SHORT
         + 1
#endif
      ;
}

int expressions(int a) {
  int x;
  x = a +
#ifdef SHORT
      3;
#else
      4;
#endif
  x = x
#ifdef SHORT
      + 3
#else
      + 4
#endif
      ;
  x += add(
#ifdef SHORT
      3
#else
      4
#endif
      ,
      a);
  int values[] = {1,
#ifdef SHORT
                  2,
#endif
                  3};
  return x + values[0] + values[1];
}

int main(void) {
  if (loops() != RESULT(8, 10))
    return 1;
  if (branches(3) != RESULT(0, 8) || branches(4) != RESULT(4, 1) ||
      branches(2) != RESULT(7, 3))
    return 2;
  return expressions(1) == RESULT(14, 18) ? 0 : 3;
}
