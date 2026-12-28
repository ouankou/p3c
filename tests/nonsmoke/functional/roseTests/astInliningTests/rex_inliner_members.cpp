// The body of an inlined member function names the members of its object, with
// or without `this`.  In the caller they are the members of the object of the
// call, and never the caller's own ones.
struct point {
  int x, y;
};

struct counter {
  int n;
  int step(int by) {
    n += by;
    return n;
  }
  int run(counter &other) { return other.step(1) * 100 + step(2) + n; }
  int size() const { return sizeof(n) == sizeof(int); }
  int through(int counter::*member) const { return this->*member; }
  int shadowed(int n) const { return n * 10 + this->n; }
};

struct left {
  int v;
  int get() const { return v; }
};

struct right {
  int w;
  int get2() const { return w; }
};

struct both : left, right {
  int v;
  // The qualifier is needed: `v` alone is another member.
  int all() const { return v * 100 + left::v * 10 + left::get() + get2() + w; }
  static int count() { return 3; }
  int with_static() const { return count() + v; }
};

struct holder {
  counter inner;
  counter *next;
  int data[3];
  int sum() const {
    int result = inner.n + next->n;
    for (int i = 0; i < 3; ++i)
      result += data[i];
    return result;
  }
  // The members of a class in the body belong to its own objects.
  int nested() const {
    struct local {
      int data;
      int get() const { return data + this->data; }
    };
    local object = {data[0]};
    return object.get() + data[1];
  }
  point pair() const {
    point result = {data[0], data[2]};
    return result;
  }
};

// The instance of a member function has no text of its own.
template <class T, int N> struct row {
  T data[N];
  T &at(int i) { return data[i]; }
  const T &get(int i) const { return this->data[i]; }
  void swap(int i, int j) {
    T value = at(i);
    at(i) = at(j);
    at(j) = value;
  }
  T sum() const {
    T result = T();
    for (int i = 0; i < N; ++i)
      result += get(i);
    return result;
  }
  T loop() const {
    T result = T();
    for (T value : data)
      result += value;
    return result;
  }
  static T zero() { return T(); }
};

struct caller {
  int n;
  int v;
  int data;
  int call(counter &other, both &object) {
    int first = other.step(5);
    int second = object.all();
    return first * 1000 + second + n + v + data;
  }
};

int main() {
  counter a = {1};
  counter b = {10};
  int sum = a.run(b);
  if (sum != 1106 || a.n != 3 || b.n != 11)
    return 1;
  int size = a.size();
  int through = b.through(&counter::n);
  int shadowed = a.shadowed(7);
  if (size != 1 || through != 11 || shadowed != 73)
    return 2;

  both object;
  object.left::v = 2;
  object.w = 4;
  object.v = 3;
  int all = object.all();
  int with_static = object.with_static();
  if (all != 330 || with_static != 6)
    return 3;

  holder h = {{1}, &b, {7, 8, 9}};
  int total = h.sum();
  int nested = h.nested();
  point pair = h.pair();
  if (total != 36 || nested != 22 || pair.x != 7 || pair.y != 9)
    return 4;

  row<int, 3> r = {{1, 2, 4}};
  r.swap(0, 2);
  r.at(1) = 5;
  int elements = r.sum();
  int loop = r.loop();
  int zero = row<int, 3>::zero();
  if (r.data[0] != 4 || elements != 10 || loop != 10 || zero != 0)
    return 5;

  caller c = {1, 2, 3};
  int called = c.call(b, object);
  return called == 16336 && c.n == 1 && b.n == 16 ? 0 : 6;
}
