// In instantiated functions, all uses of a template parameter of class type
// refer to one constant object for each value.  A pointer past an object is an
// addition, which has no address itself.
#include "rose.h"

#include <map>
#include <set>
#include <string>

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);
  ROSE_ASSERT(frontendExitStatus(project) == 0);

  std::map<std::string, std::set<SgVariableSymbol *>> objects;
  std::set<std::string> functions;
  VariantVector kinds(V_SgTemplateInstantiationFunctionDecl);
  for (SgNode *node : NodeQuery::queryMemoryPool(kinds)) {
    auto *function = isSgTemplateInstantiationFunctionDecl(node);
    const std::string name = function->get_templateName().getString();
    if (function->get_definition() == nullptr ||
        (name != "address" && name != "refer_to" && name != "member"))
      continue;
    // The name with the argument, such as "member<point{1, 2}>"
    const std::string full_name = function->get_name().getString();
    const std::string value = full_name.substr(name.size());
    functions.insert(full_name);
    for (SgNode *use :
         NodeQuery::querySubTree(function->get_definition(), V_SgVarRefExp)) {
      SgVariableSymbol *symbol = isSgVarRefExp(use)->get_symbol();
      SgInitializedName *variable = symbol->get_declaration();
      if (isSgClassDefinition(variable->get_scope()))
        continue;
      ROSE_ASSERT(SageInterface::isConstType(isSgVarRefExp(use)->get_type()));
      auto *initializer =
          isSgConstructorInitializer(variable->get_initializer());
      ROSE_ASSERT(initializer != nullptr);
      ROSE_ASSERT(initializer->get_args()->get_expressions().size() == 2);
      objects[value].insert(symbol);
    }
  }

  ROSE_ASSERT(functions.size() == 4);
  ROSE_ASSERT(objects.size() == 2);
  std::set<SgVariableSymbol *> all;
  for (const auto &[value, symbols] : objects) {
    ROSE_ASSERT(symbols.size() == 1);
    all.insert(*symbols.begin());
  }
  ROSE_ASSERT(all.size() == 2);

  size_t pointers_past_objects = 0;
  VariantVector arguments(V_SgTemplateArgument);
  for (SgNode *node : NodeQuery::queryMemoryPool(arguments)) {
    SgExpression *value = isSgTemplateArgument(node)->get_expression();
    if (value == nullptr)
      continue;
    for (SgNode *addition : NodeQuery::querySubTree(value, V_SgAddOp)) {
      ROSE_ASSERT(isSgAddressOfOp(addition->get_parent()) == nullptr);
      if (isSgAddressOfOp(isSgAddOp(addition)->get_lhs_operand()))
        ++pointers_past_objects;
    }
  }
  ROSE_ASSERT(pointers_past_objects != 0);
  return 0;
}
