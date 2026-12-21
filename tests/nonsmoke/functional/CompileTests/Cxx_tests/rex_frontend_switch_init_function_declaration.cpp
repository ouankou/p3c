// A switch statement's init-statement can declare a function.  The
// function belongs to the enclosing namespace, as any function declared in
// a block does.

int rex_g(int);
int rex_g(int x) { return x; }

int rex_switch() {
  switch (int rex_g(int); rex_g(0)) {
  default:
    return 1;
  case 0:
    return 0;
  }
}

namespace rex_n {
int rex_h(int x) { return x; }
struct rex_s {
  int rex_member() {
    switch (int rex_h(int); rex_h(0)) {
    case 0:
      return 0;
    default:
      return 1;
    }
  }
};
} // namespace rex_n

int main() { return rex_switch() + rex_n::rex_s().rex_member(); }
