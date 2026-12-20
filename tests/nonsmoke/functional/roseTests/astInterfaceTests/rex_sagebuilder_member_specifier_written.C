#include "rose.h"

#include <string>

// A producer other than the frontend writes a member's specifiers on the
// declaration it builds in the member's class, and on no declaration outside
// it.
int main() {
  using SageBuilder::function_declaration_ownership;

  SgSourceFile *file =
      SageBuilder::buildGeneratedSourceFile("rex_member_specifier.cpp");
  ROSE_ASSERT(file != nullptr);
  SgGlobal *global = file->get_globalScope();
  SgClassDeclaration *record = SageBuilder::buildClassDeclaration(
      SageBuilder::declaration_ownership::sourceLexical(), "RexWritten",
      global);
  SgClassDefinition *definition = record->get_definition();
  ROSE_ASSERT(definition != nullptr);

  // `static int counted();` in the class, and its definition outside it.
  SgMemberFunctionDeclaration *counted =
      SageBuilder::buildNondefiningMemberFunctionDeclaration(
          function_declaration_ownership::sourceLexical(), "counted",
          SageBuilder::buildIntType(),
          SageBuilder::buildFunctionParameterList(), definition);
  counted->get_declarationModifier().get_storageModifier().setStatic();
  SgMemberFunctionDeclaration *counted_definition =
      SageBuilder::buildDefiningMemberFunctionDeclaration(
          function_declaration_ownership::sourceLexicalIn(global), "counted",
          SageBuilder::buildIntType(),
          SageBuilder::buildFunctionParameterList(), definition, false, 0,
          counted, nullptr);
  ROSE_ASSERT(counted_definition->get_parent() == global);

  // A member whose canonical declaration exists only among the class's
  // auxiliary declarations, defined in the class.
  SgMemberFunctionDeclaration *shape =
      SageBuilder::buildNondefiningMemberFunctionDeclaration(
          function_declaration_ownership::semanticAuxiliary(), "shape",
          SageBuilder::buildVoidType(),
          SageBuilder::buildSemanticFunctionParameterList(
              SageBuilder::buildFunctionParameterList()),
          definition);
  ROSE_ASSERT(isSgAuxiliaryDeclarationList(shape->get_parent()) != nullptr);
  shape->get_functionModifier().setVirtual();
  shape->get_declarationModifier().setFinal();
  SgMemberFunctionDeclaration *shape_definition =
      SageBuilder::buildDefiningMemberFunctionDeclaration(
          function_declaration_ownership::sourceLexical(), "shape",
          SageBuilder::buildVoidType(),
          SageBuilder::buildFunctionParameterList(), definition, false, 0,
          shape, nullptr);
  ROSE_ASSERT(shape_definition->get_parent() == definition);

  ROSE_ASSERT(shape_definition->get_functionModifier().isVirtual());
  ROSE_ASSERT(shape_definition->get_source_virtual_written());
  ROSE_ASSERT(shape_definition->get_source_final_written());
  ROSE_ASSERT(!shape_definition->get_source_pure_specifier_written());
  ROSE_ASSERT(!shape_definition->get_source_override_written());
  ROSE_ASSERT(!shape->get_source_virtual_written());
  ROSE_ASSERT(!counted->get_source_static_unwritten());
  ROSE_ASSERT(!counted_definition->get_declarationModifier()
                   .get_storageModifier()
                   .isStatic());

  const std::string counted_text = counted->unparseToString();
  const std::string counted_definition_text =
      counted_definition->unparseToString();
  const std::string shape_text = shape_definition->unparseToString();
  if (counted_text.find("static int counted()") == std::string::npos ||
      counted_definition_text.find("static") != std::string::npos ||
      shape_text.find("virtual void shape() final") == std::string::npos) {
    fprintf(stderr, "unexpected output:\n%s\n%s\n%s\n", counted_text.c_str(),
            counted_definition_text.c_str(), shape_text.c_str());
    return 1;
  }
  return 0;
}
