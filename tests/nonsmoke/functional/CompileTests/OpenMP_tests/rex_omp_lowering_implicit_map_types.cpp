// The map types of variables that target regions use without a clause for them:
// 545 = to, 547 = tofrom
struct point {
  int x, y;
};
struct cache {
  int value;
  mutable int uses;
};
struct derived : cache {};
struct owner {
  struct {
    cache parts[2];
  } inner;
};
struct counter {
  static cache shared;
  int value;
};
struct node {
  typedef const node &link;
  link self;
  cache &elsewhere;
  int value;
};

int main() {
  int count = 0;
  const point constant[2] = {{1, 2}, {3, 4}};
  const cache writable[2] = {{5, 6}, {7, 8}};
  const derived inherited = {};
  const owner nested = {};
  const counter with_static = {9};
  constexpr cache known = {10, 11};
  point variable = {12, 13};
  cache other = {14, 15};
  const node cyclic = {cyclic, other, 16};
#pragma omp target // expect: 545
  (void)constant[1].x;
#pragma omp target // expect: 547
  writable[1].uses = 1;
#pragma omp target // expect: 547
  inherited.uses = 2;
#pragma omp target // expect: 547
  nested.inner.parts[1].uses = 3;
#pragma omp target // expect: 545
  (void)with_static.value;
#pragma omp target // expect: 545
  (void)cyclic.value;
#pragma omp target // expect: 547
  known.uses = 4;
#pragma omp target // expect: 547
  variable.x = 5;
  return count;
}
