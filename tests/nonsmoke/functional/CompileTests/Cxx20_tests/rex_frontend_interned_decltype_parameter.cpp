// Clang interns a dependent decltype across templates, so the canonical
// return type of libstdc++'s basic_string operator<=> carries the expression
// of basic_string_view's operator<=>, which names that template's _Traits.
// The return type of the operator used here binds _Traits to its own
// template parameter.
#include <string>

bool string_less(const std::string &a, const std::string &b) {
  return (a <=> b) < 0;
}
