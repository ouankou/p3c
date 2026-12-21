// A block-scope function declaration redeclares the function of its
// enclosing namespace, whether it is written in a block, a nested block, or an
// if statement's init-statement.

namespace rex_n {
int rex_value(int);

int rex_caller() {
  int rex_value(int);
  {
    int rex_value(int);
  }
  if (int rex_value(int); true) {
    return rex_value(1);
  }
  return 0;
}

int rex_value(int x) { return x; }
} // namespace rex_n

int main() { return rex_n::rex_caller() - 1; }
