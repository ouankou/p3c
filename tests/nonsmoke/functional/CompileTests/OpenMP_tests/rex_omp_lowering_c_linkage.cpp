// Blocks of `extern "C"` functions declare functions with C linkage, and so do
// later declarations of these without it.
extern "C" int direct(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int next(int);
    n = next(n);
  }
  return n;
}
extern "C" int next(int n) { return n + 1; }

extern "C" {
int around(int n) {
  int twice(int), *none(int);
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    n = twice(n) + (none(n) == 0);
  }
  return n;
}
struct Item {
  int size;
  int member(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
    {
      int twice(int);
      n = twice(n) + size;
    }
    return n;
  }
};
}

extern "C" int earlier(int n) {
  int square(int);
  return square(n);
}
int inherited(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int square(int);
    n = square(n);
  }
  return n;
}

// The definition has its linkage from the block.
extern "C" int first(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int later(int);
    extern int count;
    n = later(n) + count;
  }
  return n;
}
int count = 5;
int later(int n) { return n * 3; }

// Its next declaration is the one in the class.
extern "C" int befriended(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int secret(int);
    n = secret(n);
  }
  return n;
}
class Secret {
  friend int secret(int);
  static int value;
};
int Secret::value = 6;
int secret(int n) { return n + Secret::value; }

// Another function of this name
int shared(double n) { return n > 0 ? 100 : 200; }
extern "C" int hidden(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int shared(int);
    n = shared(n);
  }
  return n;
}
int visible(int n) { return shared(n); }
extern "C" int shared(int n) { return n - 1; }

static int own(int n) { return n + 7; }
extern "C" int internal(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int own(int);
    n = own(n);
  }
  return n;
}

// Not in front of this one
int plain(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int ordinary(int);
    n = ordinary(n);
  }
  return n;
}
int ordinary(int n) { return n + 9; }

extern "C" int twice(int n) { return n * 2; }
extern "C" int *none(int) { return 0; }
extern "C" int square(int n) { return n * n; }

int main() {
  Item item = {4};
  if (direct(1) != 2 || around(3) != 7 || item.member(3) != 10)
    return 1;
  if (earlier(3) != 9 || inherited(4) != 16 || first(2) != 11)
    return 2;
  if (hidden(5) != 4 || visible(5) != 100 || internal(1) != 8 || plain(1) != 10)
    return 3;
  return befriended(1) == 7 ? 0 : 4;
}
