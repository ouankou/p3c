// A method's declaration is translated after its class is populated, even
// when the class comes from a system header: the trailing return type of
// RexSystemMap::find names the field `tree`.
#include "rex_frontend_system_member_signature_class_population.hpp"

struct Table {
  RexSystemMap<int> entries;
  int find(int key) const { return entries.find(key); }
};

int main() {
  Table table;
  return table.find(1);
}
