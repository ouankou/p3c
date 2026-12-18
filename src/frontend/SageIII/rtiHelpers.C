#include "rtiHelpers.h"
#include "sage3basic.h"

std::ostream &operator<<(std::ostream &os, const SgName &n) {
  return os << "\"" << n.str() << "\"";
}
std::ostream &operator<<(std::ostream &os, const SgLabelSymbolPtrList &) {
  return os;
}
