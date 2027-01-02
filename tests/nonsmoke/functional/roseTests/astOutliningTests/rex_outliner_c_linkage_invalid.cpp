// Only the block of `first` gives this function C linkage.  The block of
// `second` can't say so when the other one is in a separate file.
extern "C" int first(int n) {
#pragma rose_outline
  {
    int next(int);
    n = next(n);
  }
  return n;
}
int second(int n) {
  int next(int);
  return next(n);
}

int main() { return first(1) - second(1); }
