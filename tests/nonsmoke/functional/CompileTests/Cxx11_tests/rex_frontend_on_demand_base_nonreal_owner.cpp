// The class template named by another namespace's default template argument
// is translated on demand from that argument; the nonreal declaration of its
// dependent base is still owned by the class template itself.
#include "rex_frontend_on_demand_base_nonreal_owner.hpp"

int main() {
  rex_list::list<int> numbers;
  numbers.alloc.value = 1;
  return numbers.alloc.value - 1;
}
