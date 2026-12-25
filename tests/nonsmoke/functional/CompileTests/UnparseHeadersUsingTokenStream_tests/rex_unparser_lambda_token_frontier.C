// A lambda is part of the text of the statement that holds it.  A change inside
// the lambda makes the AST print that statement, and the statements around it
// keep their tokens.  The translator renames each `*_rename_me` declaration.
#include "rex_unparser_lambda_token_frontier.h"

int keep() {
  auto kept = [](int   k) { return k; }; // unchanged marker
  return kept(1);
}

int body() {
  int   before = 1;
  // before marker
  auto change = [before](int a) {
    int b_rename_me = a + before;
    return b_rename_me;
  };
  return   change(1);
}

int nested() {
  auto change = [](int a) {
    auto inner = [a] {
      int n_rename_me = a;
      return n_rename_me;
    };
    return inner();
  };
  return   change(3);
}

template <class F> int call(F f) { return f(4); }

int argument() {
  return call([](int a) {
    if (a) {
      int i_rename_me = a;
      return i_rename_me;
    }
    return 0;
  });
}

auto global = [](int   g) { return g; }; // global marker

auto global_change = [] {
  int g_rename_me = 5;
  return g_rename_me;
};

int main() {
  return keep() + body() + nested() + argument() + global(1) +
                 global_change() + h_keep() + h_change() !=
         1 + 2 + 3 + 4 + 1 + 5 + 1 + 1;
}
