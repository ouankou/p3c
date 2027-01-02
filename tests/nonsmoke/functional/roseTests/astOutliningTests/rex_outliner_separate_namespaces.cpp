// The outlined function gets a file of its own, which only declares the
// functions that the source file defines. A function can be defined outside of
// its namespace, but not declared there.
namespace outer {
int plain(int n);
int defaults(int n, int step = 3);
int overloaded(int n);
int overloaded(double n);
namespace inner {
int nested(int n);
struct counter {
  static int next(int n);
};
template <typename T> T doubled(T n);
template <typename T> T specialized(T n);
} // namespace inner
inline namespace version {
int current(int n);
}
int reopened(int n);
} // namespace outer

// A comment in front of a definition
int outer::plain(int n) { return n + 1; }
int outer::defaults(int n, int step) { return n + step; }
int outer::overloaded(int n) { return n + 4; }
int outer::overloaded(double) { return -1; }
#define OFFSET 5
int outer::inner::nested(int n) { return n + OFFSET; }
int outer::inner::counter::next(int n) { return n + 6; }
template <typename T> T outer::inner::doubled(T n) { return n * 2; }
template <> int outer::inner::specialized<int>(int n) { return n + 7; }
int outer::current(int n) { return n + 8; }

namespace outer {
int reopened(int n) { return n + 9; }
} // namespace outer

int calls(int n) {
  int sum = 0;
#pragma rose_outline
  {
    sum += outer::plain(n) + outer::defaults(n) + outer::overloaded(n);
    sum += outer::inner::nested(n) + outer::inner::counter::next(n);
    sum += outer::inner::doubled(n) + outer::inner::specialized(n);
    sum += outer::current(n) + outer::reopened(n);
  }
  return sum;
}

int main() { return calls(10) == 143 && calls(0) == 43 ? 0 : 1; }
