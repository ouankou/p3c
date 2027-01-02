// The outlined function gets a file of its own, which needs the definitions of
// the static and inline functions. Only the first declaration has to have the
// keyword.
static int plain(int n);
static int counter();
static int grouped(int n), last(int n);
inline int shared(int n);
inline int shared_counter();
static auto deduced(int n);
inline auto shared_deduced(int n);

int plain(int n) { return n + 1; }
int counter() {
  static int calls = 0;
  return ++calls;
}

auto deduced(int n) { return n + 10; }
auto shared_deduced(int n) { return n + 11; }

namespace outer {
static int near(int n);
static int far(int n);
inline int shared(int n);
namespace inner {
static int nested(int n);
}
struct list {
  inline int size(int n) const;
  inline static int next(int n);
};
int near(int n) { return n + 3; }
int inner::nested(int n) { return n + 4; }
} // namespace outer
int outer::far(int n) { return n + 5; }
int outer::shared(int n) { return n + 6; }
int outer::list::size(int n) const { return n + 7; }
int outer::list::next(int n) { return n + 8; }

int calls(int n) {
  int sum = 0;
#pragma rose_outline
  {
    sum += plain(n) + grouped(n) + last(n) + shared(n);
    sum += deduced(n) + shared_deduced(n);
    sum += counter() * 1000 + shared_counter() * 10000;
    sum += outer::near(n) + outer::far(n) + outer::inner::nested(n);
    sum += outer::shared(n) + outer::list().size(n) + outer::list::next(n);
  }
  return sum;
}

int grouped(int n) { return n + 2; }
int last(int n) { return n + grouped(1); }
int shared(int n) { return n + 9; }
int shared_counter() {
  static int calls = 0;
  return ++calls;
}

int main() {
  bool right = calls(10) == 11189 && counter() == 2 && shared_counter() == 2;
  right = right && calls(0) == 33069;
  return right ? 0 : 1;
}
