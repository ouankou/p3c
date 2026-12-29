#include "rose.h"

// Replaces the enumerators of the program by references that don't know how the
// source wrote them. The output has to compile.
int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);
  size_t replaced = 0;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgEnumVal)) {
    auto *written = isSgEnumVal(node);
    if (isSgEnumDeclaration(SageInterface::getEnclosingStatement(written)))
      continue; // the value of an enumerator
    SgSymbol *symbol = nullptr;
    for (SgInitializedName *enumerator :
         isSgEnumDeclaration(
             written->get_declaration()->get_definingDeclaration())
             ->get_enumerators())
      if (enumerator->get_name() == written->get_name())
        symbol = enumerator->get_symbol_from_symbol_table();
    SageInterface::replaceExpression(
        written, SageBuilder::buildEnumVal(isSgEnumFieldSymbol(symbol)));
    ++replaced;
  }
  ROSE_ASSERT(replaced == 7);
  return backend(project);
}
