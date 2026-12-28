// The body of an inlined lambda names the captured variables themselves.  This
// is right for references, and for copies of variables that never change.  Any
// other lambda, and any of another run of a function, stays a call.
struct point {
  int x, y;
  int sum() const { return x + y; }
};

struct shape {
  int n;
  int by_copy() {
    auto add = [=](int k) { return n + k; };
    return add(1);
  }
  int by_this() {
    auto add = [this](int k) {
      n += k;
      return this->n;
    };
    int first = add(2);
    return first * 10 + n;
  }
  // These closures outlive the inlined body, so they need the pointer itself.
  auto keep_this() {
    return [this](int k) { return n + k; };
  }
  auto keep_reference() {
    return [&](int k) { return n + k; };
  }
  auto keep_object() {
    return [*this](int k) { return n + k; };
  }
  int object() {
    auto add = [*this](int k) { return n + k; };
    n = 0;
    int result = add(1);
    n = result;
    return result;
  }
};

auto make(int n) {
  return [n](int k) { return n * k; };
}

template <class T> struct keep {
  T value;
};
auto make_kept(int n) {
  auto multiply = [n](int k) { return n * k; };
  return keep<decltype(multiply)>{multiply};
}

int main() {
  int constant = 10;
  auto copy = [constant](int k) { return constant + k; };
  int copied = copy(1);

  int changed = 10;
  auto old = [changed](int k) { return changed + k; };
  changed = 20;
  int unchanged = old(1);

  int counter = 1;
  auto count = [counter]() mutable { return ++counter; };
  int once = count();
  int twice = count();
  if (copied != 11 || unchanged != 11 || once != 2 || twice != 3 ||
      counter != 1)
    return 1;

  auto initialized = [value = 3](int k) { return value * k; };
  int product = initialized(2);

  int target = 5;
  int &alias = target;
  auto of_reference = [alias] { return alias; };
  target = 6;
  int value = of_reference();
  if (product != 6 || value != 5)
    return 2;

  point p = {1, 2};
  auto change = [&](int k) {
    p.x += k;
    point q = {k, k};
    return p.x + q.y + (&p)->y;
  };
  int moved = change(4);
  auto sum = [&p] { return p.sum(); };
  int both = sum();
  if (moved != 11 || p.x != 5 || both != 7)
    return 3;

  auto outer = [&] {
    auto inner = [&] { return p.y * 2; };
    return inner() + 1;
  };
  int nested = outer();
  {
    int constant = 100;
    int hidden = copy(2);
    if (nested != 5 || hidden != 12 || constant != 100)
      return 4;
  }

  shape s = {5};
  int by_copy = s.by_copy();
  int by_this = s.by_this();
  if (by_copy != 6 || by_this != 77 || s.n != 7)
    return 5;
  auto kept_this = s.keep_this();
  auto kept_reference = s.keep_reference();
  auto kept_object = s.keep_object();
  s.n = 8;
  int k1 = kept_this(1);
  int k2 = kept_reference(2);
  int k3 = kept_object(3);
  int k4 = s.object();
  if (k1 != 9 || k2 != 10 || k3 != 10 || k4 != 9)
    return 6;

  auto made = make(3);
  auto made_kept = make_kept(4);
  int m1 = made(2);
  int m2 = made_kept.value(2);
  return m1 == 6 && m2 == 8 ? 0 : 7;
}
