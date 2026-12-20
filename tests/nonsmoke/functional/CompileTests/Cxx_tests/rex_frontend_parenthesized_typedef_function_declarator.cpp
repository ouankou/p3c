// A declarator that takes its function type from a typedef can write its
// name in parentheses: at namespace scope, as a friend, and as a member.  A
// friend's `::`-qualified name needs them after the typedef name, since
// `Unary ::N::thrice` would read as `Unary::N::thrice`.

typedef int Unary(int);

Unary(twice);

namespace N {
Unary(thrice);
}

class Box {
  friend Unary(twice);
  friend Unary(::N::thrice);
  friend Unary(::twice);
  static Unary(scale);
  static int factor;

public:
  static Unary(apply);
};

int Box::factor = 4;

int twice(int x) { return x * 2 + Box::factor - 4; }
int N::thrice(int x) { return x * 3 + Box::factor - 4; }
int Box::scale(int x) { return x * factor; }
int Box::apply(int x) { return scale(x); }

int main() { return twice(1) + N::thrice(1) + Box::apply(1) - 9; }
