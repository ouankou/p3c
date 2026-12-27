// The variable of a compound literal belongs to the scope around it, which can
// be the statement that is being copied.
struct point {
  int x, y;
};

int fill(int n, struct point *p) {
  while (n-- > 4)
    p[n] = (struct point){n, 1};
  while (((struct point){n, 1}).x > 3)
    n--;
  do
    p[n] = (struct point){n, 2};
  while (n-- > ((struct point){1, 2}).x);
  switch (((struct point){n, 1}).x)
  case 1:
    p[0] = (struct point){n, 3};
  switch (n) {
  case 0:
    p[0] = (struct point){n, 4};
    break;
  default:
    p[1] = (struct point){n, 5};
  }
  for (int *q = (int[]){1, 2, 0}; *q; q++)
    p[*q] = (struct point){.y = *q};
  if (((struct point){n, 1}).x > 3)
    p[2] = (struct point){n, 6};
  else
    p[3] = (struct point){n, 7};
  return n;
}
