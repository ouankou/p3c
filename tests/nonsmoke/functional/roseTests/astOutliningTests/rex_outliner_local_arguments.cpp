// Outlined blocks with local classes, lambdas and objects of class templates as
// arguments
static int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1

template <typename T> int size() { return sizeof(T); }
template <typename T> int get(T value) { return value.a; }
template <typename T> int sum(const T &first, const T &second) {
  return first.a + second.a;
}
template <typename T> struct box {
  T value;
  int get() const { return value.a; }
};
template <typename T> struct list {
  T *data;
  int length;
  list(T *start, int size);
  list(const list &other);
  list &operator=(const list &other);
  int last() const { return data[length - 1]; }
};
template <typename T>
list<T>::list(T *start, int size) : data(start), length(size) {}
template <typename T>
list<T>::list(const list &other) : data(other.data), length(other.length) {}
template <typename T> list<T> &list<T>::operator=(const list &other) {
  data = other.data;
  return *this;
}
template <typename F> int by_value(F function) { return function(3); }
template <typename F> int by_reference(F &&function) { return function(3); }
template <typename F> int by_const(const F &function) { return function(3); }
template <typename F> F each(int *first, int *last, F function) {
  for (; first != last; ++first)
    function(*first);
  return function;
}

static int written_arguments(int start) {
#pragma rose_outline
  {
    struct local {
      int a;
      int b[3];
    };
    enum kind { small, large = 7 };
    typedef local other;
    start += size<local>() / sizeof(int) + get<local>(local{5, {}});
    start +=
        sum<other>(local{1, {}}, other{2, {}}) + size<kind>() - sizeof(kind);
    box<local> one = {{3, {}}};
    start += one.get() + size<box<local>>() / sizeof(int);
  }
  return start;
}

static int deduced_arguments(int start) {
#pragma rose_outline
  {
    class hidden {
      int number;
      hidden(int n) : number(n), a(2 * n) {}

    public:
      int a;
      static hidden make(int n) { return hidden(n); }
      int get() const { return number; }
    };
    hidden one = hidden::make(4);
    start += get(one) + get(hidden::make(1)) + sum(one, hidden::make(2));
    start += one.get();
  }
  return start;
}

static int temporary_lambdas(int start) {
  int factor = 2;
#pragma rose_outline
  {
    start += by_value([](int x) { return x + 1; });
    start += by_value([&](int x) { return x * factor; });
    start += by_const([=](int x) { return x * factor; });
    start += by_reference([&](int x) {
      factor += x;
      return factor;
    });
  }
  return start + factor;
}

static int named_lambdas(int start) {
  int list[3] = {1, 2, 3}, count = 0;
#pragma rose_outline
  {
    auto add = [&count, start](int x) { count += x + start; };
    each(list, list + 3, add);
    each(list, list + 3, [&](int &x) { x *= count; });
    auto twice = [](int x) { return 2 * x; };
    auto nested = [&](int x) {
      return by_value([&](int y) { return x + y + list[0]; });
    };
    start += by_value(twice) + by_const(nested) + by_reference(nested);
  }
  return start + list[2] + count;
}

// The copies of a lambda keep the values that the variables had.
static int captured_copies(int factor) {
  int all[2] = {1, 2}, sum = 0, start = 4;
#pragma rose_outline
  {
    auto by_default = [=](int x) { return x * factor + all[1]; };
    auto by_name = [factor, all](int x) { return x * factor + all[1]; };
    auto shared = [&](int x) { return x * factor + all[1]; };
    auto counter = [start](int x) mutable { return start += x; };
    factor = 5;
    all[1] = 7;
    sum = by_value(by_default) * 100 + by_name(3) * 10 + shared(3);
    sum += counter(1) * 10000;
    sum += counter(2) * 10000;
  }
  return sum + start + factor;
}

static int objects(int start) {
  int numbers[4] = {1, 2, 3, 4};
  list<int> all(numbers, 4), some(numbers, 2);
#pragma rose_outline
  {
    start += all.last() * 10 + some.last();
    some = all;
  }
  return start + some.last() + some.data[2];
}

int main() {
  CHECK(written_arguments(100) == 100 + 4 + 5 + 3 + 3 + 4);
  CHECK(deduced_arguments(100) == 100 + 8 + 2 + 12 + 4);
  CHECK(temporary_lambdas(100) == 100 + 4 + 6 + 6 + 5 + 5);
  CHECK(named_lambdas(1) == 1 + 6 + 15 + 15 + 27 + 9);
  CHECK(captured_copies(2) == (5 + 7) * 10000 + 800 + 80 + 22 + 4 + 5);
  CHECK(objects(100) == 100 + 42 + 2 + 3);
  return errors;
}
