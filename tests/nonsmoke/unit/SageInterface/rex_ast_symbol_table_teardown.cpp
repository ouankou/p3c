#include "rose.h"

// A symbol table owns the symbols that name it as parent: deleting the table
// deletes them.  A symbol removed from the table is no longer owned by it.
int main() {
  auto *table = new SgSymbolTable();
  auto *type = new SgTypeDefault();
  auto *owned = new SgFunctionTypeSymbol(SgName("rex_owned"), type);
  auto *removed = new SgFunctionTypeSymbol(SgName("rex_removed"), type);
  table->insert(SgName("rex_owned"), owned);
  table->insert(SgName("rex_removed"), removed);
  ROSE_ASSERT(owned->get_parent() == table && removed->get_parent() == table);
  table->remove(removed);
  ROSE_ASSERT(removed->get_parent() == nullptr);
  delete table;
  ROSE_ASSERT(!SgNode::isLiveNode(owned));
  ROSE_ASSERT(SgNode::isLiveNode(removed) && SgNode::isLiveNode(type));
  delete removed;
  delete type;

  // A type indexed in a type table names its index symbol as parent.  Deleting
  // the table deletes the index, and the type outlives it with no parent.
  auto *types = new SgTypeTable();
  auto *indexed = new SgTypeDefault();
  types->insert_type(SgName("rex_default"), indexed);
  auto *index = isSgFunctionTypeSymbol(indexed->get_parent());
  ROSE_ASSERT(index != nullptr && index->get_type() == indexed &&
              index->get_parent() == types->get_type_table());
  delete types;
  ROSE_ASSERT(!SgNode::isLiveNode(index));
  ROSE_ASSERT(SgNode::isLiveNode(indexed) && indexed->get_parent() == nullptr);
  delete indexed;

  // Deleting an indexed type deletes its index and removes it from the table.
  types = new SgTypeTable();
  indexed = new SgTypeDefault();
  types->insert_type(SgName("rex_default"), indexed);
  index = isSgFunctionTypeSymbol(indexed->get_parent());
  ROSE_ASSERT(index != nullptr);
  delete indexed;
  ROSE_ASSERT(!SgNode::isLiveNode(index) &&
              types->lookup_type(SgName("rex_default")) == nullptr);
  delete types;
  return 0;
}
