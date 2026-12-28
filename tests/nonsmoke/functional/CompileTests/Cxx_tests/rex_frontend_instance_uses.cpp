// Uses of class templates that the source has only once, in a template: in the
// instances, a bit-field's width and the lambdas have no source position.
template <class T> struct box {
  T value;
};

template <class T, int N> struct holder {
  unsigned first : sizeof(box<T>);
  unsigned second : N + int(sizeof(T));
  unsigned : 0;
  unsigned sum(box<T> b) {
    return [&](box<T> a, box<box<T>> c) {
      box<T> d = a;
      return unsigned(d.value + b.value + c.value.value);
    }(b, box<box<T>>{b});
  }
};

template <class T> int call() {
  auto f = [](box<T> a) { return int(a.value); };
  return f(box<T>{3}) +
         [](auto x, const box<T> &a) { return int(x + a.value); }(1, box<T>{4});
}

int main() {
  holder<int, 3> object = {1, 2};
  return call<long>() == 8 && object.sum(box<int>{1}) == 3 ? 0 : 1;
}
