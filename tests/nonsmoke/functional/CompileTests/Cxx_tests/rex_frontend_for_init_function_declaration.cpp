// A for statement's init-statement can declare a function.  The function
// belongs to the enclosing namespace, as any function declared in a block
// does, and is written unqualified.

int rex_g(int);
int rex_g(int x) { return x; }

int rex_for() {
  int count = 0;
  // A redeclaration of a namespace function.
  for (int rex_g(int); count < rex_g(2);)
    ++count;
  // The first declaration of a function the program never calls.
  for (void rex_unused(); count < 3;)
    ++count;
  return count == 3 ? 0 : 1;
}

namespace rex_n {
int rex_h(int x) { return x; }
struct rex_s {
  int rex_member() {
    int count = 0;
    for (int rex_h(int); count < rex_h(1);)
      ++count;
    return count == 1 ? 0 : 1;
  }
};
} // namespace rex_n

int main() { return rex_for() + rex_n::rex_s().rex_member(); }
