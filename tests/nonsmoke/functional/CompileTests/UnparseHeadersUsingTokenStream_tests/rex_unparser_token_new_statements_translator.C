// Adds a declaration at the begin of each scope that is called "first_...", and
// at the end of each scope that is called "last_...".  Removes the variables
// that are called "gone_...".
#include "rose.h"

using namespace SageBuilder;
using namespace SageInterface;

static std::string nameOf(SgScopeStatement *scope) {
  if (auto *definition = isSgClassDefinition(scope))
    return definition->get_declaration()->get_name().getString();
  if (auto *definition = isSgNamespaceDefinitionStatement(scope))
    return definition->get_namespaceDeclaration()->get_name().getString();
  if (auto *definition = isSgFunctionDefinition(scope->get_parent()))
    return definition->get_declaration()->get_name().getString();
  return "";
}

int main(int argc, char *argv[]) {
  SgProject *project = frontend(argc, argv);
  std::vector<SgScopeStatement *> scopes;
  std::vector<SgStatement *> gone;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgStatement)) {
    if (!isSgStatement(node)->get_file_info()->isOutputInCodeGeneration())
      continue;
    if (auto *scope = isSgScopeStatement(node)) {
      const std::string name = nameOf(scope);
      if (name.find("first_") == 0 || name.find("last_") == 0)
        scopes.push_back(scope);
    } else if (auto *declaration = isSgVariableDeclaration(node)) {
      const std::string name =
          declaration->get_variables().front()->get_name().getString();
      if (name.find("gone_") == 0)
        gone.push_back(declaration);
    }
  }
  int count = 0;
  for (SgScopeStatement *scope : scopes) {
    SgVariableDeclaration *declaration = buildVariableDeclaration(
        "new" + std::to_string(++count), buildIntType(), nullptr, scope);
    if (nameOf(scope).find("first_") == 0)
      prependStatement(declaration, scope);
    else
      appendStatement(declaration, scope);
  }
  for (SgStatement *statement : gone)
    removeStatement(statement);
  return backend(project);
}
