#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "rose.h"

#include <iostream>

// Every directive of the input follows a statement "(void)(expression);" and
// has a clause "if(expression)". Both expressions must have the same type.

namespace {

SgType *valueType(SgExpression *expression) {
  return Rose::AST::unspelledType(
      Rose::AST::referencedType(expression->get_type()));
}

} // namespace

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr && frontendExitStatus(project) == 0);
  size_t openmp = 0;
  size_t openacc = 0;
  bool failed = false;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgExpression)) {
    SgExpression *condition = nullptr;
    if (auto *clause = isSgOmpIfClause(node->get_parent())) {
      condition = clause->get_expression();
      ++openmp;
    } else if (auto *clause = isSgAccIfClause(node->get_parent())) {
      condition = clause->get_expression();
      ++openacc;
    } else {
      continue;
    }
    auto *directive = SageInterface::getEnclosingStatement(node);
    while (isSgOmpParallelStatement(directive) == nullptr &&
           isSgAccParallelStatement(directive) == nullptr)
      directive = isSgStatement(directive->get_parent());
    auto *statement =
        isSgExprStatement(SageInterface::getPreviousStatement(directive));
    ROSE_ASSERT(statement != nullptr);
    auto *discarded = isSgCastExp(statement->get_expression());
    ROSE_ASSERT(discarded != nullptr);
    SgType *expected = valueType(discarded->get_operand());
    SgType *found = valueType(condition);
    if (!SageInterface::isEquivalentType(expected, found)) {
      failed = true;
      std::cerr << "line " << directive->get_file_info()->get_line()
                << ": the type of the condition is " << found->get_mangled()
                << " instead of " << expected->get_mangled() << '\n';
    }
  }
  std::cout << openmp << " OpenMP and " << openacc << " OpenACC directives\n";
  return failed || openmp == 0 || openmp != openacc ? 1 : 0;
}
