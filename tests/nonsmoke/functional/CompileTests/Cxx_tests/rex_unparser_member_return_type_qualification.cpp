// A member function declared in its class prints its name unqualified.  The
// function type it returns keeps the qualification its parameters are written
// with, in every part of the declarator.
namespace rex_n {
typedef int rex_i;
}

int rex_take(rex_n::rex_i value) { return value; }

struct rex_owner {
  int (*nested())(rex_n::rex_i);
  static int (*static_nested())(rex_n::rex_i);
  auto trailing() -> int (*)(rex_n::rex_i);
};

int (*rex_owner::nested())(rex_n::rex_i) { return rex_take; }
int (*rex_owner::static_nested())(rex_n::rex_i) { return rex_take; }
auto rex_owner::trailing() -> int (*)(rex_n::rex_i) { return rex_take; }

template <class T> struct rex_template_owner {
  int (*nested())(rex_n::rex_i) { return rex_take; }
};

int main() {
  rex_owner owner;
  rex_template_owner<int> template_owner;
  return owner.nested()(0) + rex_owner::static_nested()(0) +
         owner.trailing()(0) + template_owner.nested()(0);
}
