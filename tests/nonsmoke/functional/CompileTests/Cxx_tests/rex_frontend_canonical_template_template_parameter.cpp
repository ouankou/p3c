// Debug-mode containers derive from __gnu_debug::_Safe_container, a class
// template with a template template parameter whose delegating constructor
// names the class through its canonical injected type.  A canonical type
// refers to that parameter through an unnamed stand-in that must be rebound
// to the declared parameter.
#define _GLIBCXX_DEBUG
#include <set>

int main() {
  std::set<int> values;
  values.insert(1);
  return static_cast<int>(values.size()) - 1;
}
