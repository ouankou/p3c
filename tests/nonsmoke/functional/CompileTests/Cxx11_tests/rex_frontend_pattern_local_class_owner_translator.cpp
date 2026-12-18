#include "rose.h"

// The function definition whose body owns a declaration, directly or through
// the body's auxiliary declarations.
static SgFunctionDefinition *owningFunctionDefinition(SgNode *node) {
  for (SgNode *parent = node->get_parent(); parent != nullptr;
       parent = parent->get_parent()) {
    if (SgFunctionDefinition *definition = isSgFunctionDefinition(parent)) {
      return definition;
    }
  }
  return nullptr;
}

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);
  ROSE_ASSERT(frontendExitStatus(project) == 0);
  project->skipfinalCompileStep(true);

  // A local class of a class template's member is written in the body of the
  // member's pattern; each instantiated member has its own instantiated local
  // class.  An instantiation that reaches the pattern's class does not adopt
  // it into its own body.
  size_t pattern_owned = 0;
  size_t instantiation_owned = 0;
  VariantVector class_variants(V_SgClassDeclaration);
  for (SgNode *node : NodeQuery::queryMemoryPool(class_variants)) {
    SgClassDeclaration *declaration = isSgClassDeclaration(node);
    ROSE_ASSERT(declaration != nullptr);
    const std::string name = declaration->get_name().getString();
    if ((name != "Guard" && name != "Holder") ||
        declaration->get_definingDeclaration() != declaration) {
      continue;
    }
    SgFunctionDefinition *body_owner = owningFunctionDefinition(declaration);
    ROSE_ASSERT(body_owner != nullptr);
    SgFunctionDeclaration *function = body_owner->get_declaration();
    ROSE_ASSERT(function != nullptr);
    const SgName member_name = name == "Guard" ? "append" : "assign";
    if (isSgTemplateMemberFunctionDeclaration(function) != nullptr) {
      ROSE_ASSERT(function->get_name() == member_name);
      ++pattern_owned;
    } else {
      SgTemplateInstantiationMemberFunctionDecl *instantiation =
          isSgTemplateInstantiationMemberFunctionDecl(function);
      ROSE_ASSERT(instantiation != nullptr &&
                  instantiation->get_templateName() == member_name);
      ++instantiation_owned;
    }
  }
  ROSE_ASSERT(pattern_owned == 2);
  ROSE_ASSERT(instantiation_owned == 2);
  return 0;
}
