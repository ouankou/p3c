#include "sage3basic.h"

SgName SgLabelRefExp::get_name() const {
  ROSE_ASSERT(p_symbol != NULL);
  return p_symbol->get_name();
}
