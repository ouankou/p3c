#include "rose.h"

// Each symbol in a symbol table names the table as its parent.  Deleting the
// table must not leave a symbol that outlives it pointing at freed memory.
int main() {
  auto *table = new SgSymbolTable();
  auto *symbol =
      new SgFunctionTypeSymbol(SgName("rex_entry"), new SgTypeDefault());
  table->insert(SgName("rex_entry"), symbol);
  ROSE_ASSERT(symbol->get_parent() == table);
  delete table;
  ROSE_ASSERT(SgNode::isLiveNode(symbol) && symbol->get_parent() == nullptr);
  delete symbol;

  // A type indexed in a type table owns its index symbol, and deleting the
  // type deletes the index.  The type can outlive the table.
  auto *types = new SgTypeTable();
  auto *type = new SgTypeDefault();
  types->insert_type(SgName("rex_default"), type);
  auto *index = isSgFunctionTypeSymbol(type->get_parent());
  ROSE_ASSERT(index != nullptr && index->get_type() == type &&
              index->get_parent() == types->get_type_table());
  delete types;
  ROSE_ASSERT(SgNode::isLiveNode(index) && index->get_parent() == nullptr);
  delete type;
  ROSE_ASSERT(!SgNode::isLiveNode(index));
  return 0;
}
