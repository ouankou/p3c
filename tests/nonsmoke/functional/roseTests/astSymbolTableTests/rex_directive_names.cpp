#include "rose.h"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

// Every directive of the input follows a statement that uses the same names.
// Both must find the same declarations.

namespace {

using Names = std::vector<std::pair<std::string, SgNode *>>;

// The names in the order of the source
void addNames(SgNode *root, Names &names) {
  for (SgNode *node : NodeQuery::querySubTree(root, V_SgExpression)) {
    if (auto *variable = isSgVarRefExp(node)) {
      SgVariableSymbol *symbol = variable->get_symbol();
      names.emplace_back(symbol->get_name(), symbol->get_declaration());
    } else if (auto *value = isSgEnumVal(node)) {
      names.emplace_back(value->get_name(), value->get_declaration());
    } else if (auto *function = isSgFunctionRefExp(node)) {
      SgFunctionSymbol *symbol = function->get_symbol();
      if (symbol->get_name() != "use")
        names.emplace_back(
            symbol->get_name(),
            symbol->get_declaration()->get_firstNondefiningDeclaration());
    }
  }
}

} // namespace

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr && frontendExitStatus(project) == 0);
  size_t openmp = 0;
  size_t openacc = 0;
  bool failed = false;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgStatement)) {
    const bool is_openacc = isSgAccParallelStatement(node) != nullptr;
    if (!is_openacc && isSgOmpParallelStatement(node) == nullptr)
      continue;
    Names found;
    for (SgNode *child : node->get_traversalSuccessorContainer())
      if (isSgStatement(child) == nullptr) // not the body
        addNames(child, found);
    auto *directive = isSgStatement(node);
    auto *expression =
        isSgExprStatement(SageInterface::getPreviousStatement(directive));
    ROSE_ASSERT(expression != nullptr);
    Names expected;
    addNames(expression, expected);
    ROSE_ASSERT(!expected.empty());
    if (found != expected) {
      failed = true;
      std::cerr << "line " << directive->get_file_info()->get_line()
                << ": the directive has other names than the statement\n";
      for (const auto &[kind, names] :
           {std::pair("statement", expected), std::pair("directive", found)})
        for (const auto &[name, declaration] : names)
          std::cerr << "  " << kind << ": " << name << ", "
                    << declaration->class_name() << " of line "
                    << declaration->get_file_info()->get_line() << '\n';
    }
    ++(is_openacc ? openacc : openmp);
  }
  std::cout << openmp << " OpenMP and " << openacc << " OpenACC directives\n";
  return failed || openmp == 0 || openmp != openacc ? 1 : 0;
}
