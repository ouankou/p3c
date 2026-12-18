#include "rose.h"

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);
  ROSE_ASSERT(frontendExitStatus(project) == 0);
  project->skipfinalCompileStep(true);

  // The written dependent base `storage_base<T>` of `allocator` names
  // allocator's own template parameter, so its nonreal declaration lives under
  // allocator's definition rather than under the namespace whose default
  // template argument first reached allocator.
  size_t dependent_bases = 0;
  VariantVector base_variants(V_SgNonrealBaseClass);
  for (SgNode *node : NodeQuery::queryMemoryPool(base_variants)) {
    SgNonrealBaseClass *base = isSgNonrealBaseClass(node);
    ROSE_ASSERT(base != nullptr);
    SgClassDefinition *definition = isSgClassDefinition(base->get_parent());
    ROSE_ASSERT(definition != nullptr);
    if (definition->get_declaration()->get_name() != "allocator") {
      continue;
    }
    SgNonrealType *written = isSgNonrealType(base->get_source_type());
    ROSE_ASSERT(written != nullptr);
    SgNonrealDecl *nonreal = isSgNonrealDecl(written->get_declaration());
    ROSE_ASSERT(nonreal != nullptr);
    ROSE_ASSERT(nonreal->get_name() == "storage_base");
    SgNode *owner = nonreal->get_parent();
    while (owner != nullptr && owner != definition &&
           isSgNamespaceDefinitionStatement(owner) == nullptr &&
           isSgGlobal(owner) == nullptr) {
      owner = owner->get_parent();
    }
    ROSE_ASSERT(owner == definition);
    ++dependent_bases;
  }
  ROSE_ASSERT(dependent_bases != 0);
  return 0;
}
