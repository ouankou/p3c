// Lambdas and statement expressions in the range of a range-based for loop.
struct range {
  int values[3];
  int *begin() { return values; }
  int *end() { return values + 3; }
};
template <typename F> range make(F f) { return {{f(1), f(2), f(3)}}; }

template <typename T> int dependent(T t) {
  int sum = 0;
  for (T x : make([t](auto i) {
         struct local {
           int value;
         } l{i};
         return t * l.value;
       }))
    sum += x;
  return sum;
}

int main() {
  int sum = 0;
  for (int x : make([&](int i) {
         for (int y : make([](int j) { return j; }))
           sum += y;
         return 2 * i;
       }))
    sum += x;
  for (int x : ({
         int k = 2;
         make([k](int i) { return k * i; });
       }))
    sum += x;
  return sum - 18 - 12 - 12 + dependent(1) - 6;
}
