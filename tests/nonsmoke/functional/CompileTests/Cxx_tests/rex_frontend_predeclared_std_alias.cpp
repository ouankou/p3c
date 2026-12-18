// GNU C++ predeclares std, so these aliases need no declaration of it; the
// output must still compile where std is not predeclared.
namespace A {
namespace s = std;
}
void f() { namespace t = std; }
namespace u = A::s;

#include <cstddef>

int main() {
  u::size_t n = 0;
  f();
  return static_cast<int>(n);
}
