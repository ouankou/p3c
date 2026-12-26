// The captures of a task depend on the template that contains it.
#include <cstdio>
#include <string>
#include <vector>

template <typename T> T fib(T n) {
  if (n < 2)
    return n;
  T a, b;
#pragma omp task shared(a) firstprivate(n)
  a = fib(n - 1);
#pragma omp task shared(b)
  b = fib(n - 2);
#pragma omp taskwait
  return a + b;
}
template <typename T> struct Tree {
  T value;
  Tree *left, *right;
  T sum() {
    T l = 0, r = 0;
    if (left) {
#pragma omp task shared(l)
      l = left->sum();
    }
    if (right) {
#pragma omp task shared(r)
      r = right->sum();
    }
#pragma omp taskwait
    return l + r + value;
  }
};
static void recursion() {
  int f = 0;
  double s = 0;
  Tree<double> a = {1, 0, 0}, b = {2, 0, 0}, c = {3, &a, &b}, d = {4, &c, 0};
#pragma omp parallel
#pragma omp single
  {
    f = fib(10);
    s = d.sum();
  }
  printf("%d %g\n", f, s);
}

template <typename T, int N = 3> struct List {
  struct Node {
    T value;
    Node *next;
  };
  enum class Mode { plain, twice };
  typedef std::vector<T> Values;
  static int alive;
  Values run(Node node, Mode mode, Values start) {
    T table[N];
    for (int i = 0; i < N; i++)
      table[i] = node.value;
#pragma omp parallel
#pragma omp single
#pragma omp task firstprivate(node, mode) shared(start, table)
    for (int i = 0; i < N; i++)
      start.push_back(mode == Mode::twice ? table[i] + node.next->value
                                          : table[i]);
    return start;
  }
};
struct Counted {
  static int alive;
  int v;
  Counted(int v) : v(v) { alive++; }
  Counted(const Counted &o) : v(o.v) {
#pragma omp atomic
    alive++;
  }
  ~Counted() {
#pragma omp atomic
    alive--;
  }
};
int Counted::alive = 0;
template <class Value, class Function> int apply(Value value, Function f) {
  int r = 0;
#pragma omp parallel
#pragma omp single
  {
    for (int i = 0; i < 4; i++) {
#pragma omp task firstprivate(i, value) shared(r)
      {
        int x = f(value, i);
#pragma omp atomic
        r += x;
      }
    }
  }
  return r;
}
template <> int apply<int, int>(int value, int other) {
  int r = 0;
#pragma omp parallel
#pragma omp single
#pragma omp task firstprivate(value) shared(r)
  r = value - other;
  return r;
}
template <typename T> void quicksort(T *a, long n) {
  if (n < 2)
    return;
  T pivot = a[n / 2];
  long i = 0, j = n - 1;
  while (i <= j) {
    while (a[i] < pivot)
      i++;
    while (pivot < a[j])
      j--;
    if (i <= j) {
      T t = a[i];
      a[i++] = a[j];
      a[j--] = t;
    }
  }
#pragma omp task if (n > 8)
  quicksort(a, j + 1);
#pragma omp task final(n < 4)
  quicksort(a + i, n - i);
#pragma omp taskwait
}
static int add(Counted c, int i) { return c.v + i; }
static void captures() {
  List<std::string> names;
  List<std::string>::Node last = {"z", nullptr}, first = {"a", &last};
  for (const std::string &s :
       names.run(first, List<std::string>::Mode::twice, {"s"}))
    printf("%s ", s.c_str());
  for (double d :
       List<double, 2>().run({1.5, nullptr}, List<double, 2>::Mode::plain, {}))
    printf("%g ", d);
  int sum;
  {
    Counted c(5);
    sum = apply(c, add);
  }
  printf("\n%d %d %d\n", sum, Counted::alive, apply(9, 4));
  int v[40];
  for (int i = 0; i < 40; i++)
    v[i] = i * 17 % 41;
#pragma omp parallel
#pragma omp single
  quicksort(v, 40);
  std::string w[5] = {"pear", "fig", "apple", "kiwi", "date"};
#pragma omp parallel
#pragma omp single
  quicksort(w, 5);
  for (int i = 0; i < 40; i++)
    printf("%d ", v[i]);
  for (int i = 0; i < 5; i++)
    printf("%s ", w[i].c_str());
  printf("\n");
}

int main() {
  recursion();
  captures();
  return 0;
}
