// Outlined blocks with functions of their own: lambdas and the members of local
// classes.  A `return` in them is no way out of the block, and the members of a
// local class belong to its own objects.
struct base {
  int v;
  int get() const { return v; }
};

template <class F> int apply(F f) { return f(1); }

struct derived : base {
  int v;

  int qualified() const {
    int r = 0;
#pragma rose_outline
    {
      r = v * 100 + base::v * 10 + base::get();
    }
    return r;
  }

  int local_class() {
    int r = 0;
#pragma rose_outline
    {
      struct inner {
        int v;
        int get() { return v; }
        int get_this() { return this->v; }
      };
      inner object = {5};
      r = object.get() * 10 + object.get_this() + v;
    }
    return r;
  }

  int lambdas() {
    int r = 0;
#pragma rose_outline
    {
      auto f = [&](int k) { return v + k; };
      auto g = [=](int k) { return v * k; };
      auto h = [this](int k) {
        if (k > 3)
          return k;
        return v - k;
      };
      r = f(1) * 100 + g(2) * 10 + h(3) + apply([&](int k) {
            v += k;
            return v;
          });
    }
    return r + v;
  }
};

int find(int limit) {
  int values[4] = {3, 5, 8, 9};
  int r = 0;
#pragma rose_outline
  {
    for (int value : values) {
      if (value == 5)
        continue;
      if (value > limit)
        break;
      r += value;
    }
  }
  return r;
}

int main() {
  derived object;
  object.base::v = 2;
  object.v = 3;
  if (object.qualified() != 322 || object.local_class() != 58)
    return 1;
  if (object.lambdas() != 468 || object.v != 4)
    return 2;
  return find(8) == 11 ? 0 : 3;
}
