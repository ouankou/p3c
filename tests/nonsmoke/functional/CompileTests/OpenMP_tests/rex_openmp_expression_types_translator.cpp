#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "rose.h"

#include <iostream>
#include <vector>

// Every directive of the input follows a statement "(void)(expression);" and
// has a clause "if(expression)". Both expressions must have the same type, call
// the same functions and contain the same strings. A clause calls a function
// template, and the statement its instance.

namespace {

SgType *valueType(SgExpression *expression) {
  return Rose::AST::unspelledType(
      Rose::AST::referencedType(expression->get_type()));
}

SgFunctionDeclaration *templateOf(SgFunctionDeclaration *function) {
  SgFunctionDeclaration *result = nullptr;
  if (auto *instance = isSgTemplateInstantiationFunctionDecl(function))
    result = instance->get_templateDeclaration();
  else if (auto *instance =
               isSgTemplateInstantiationMemberFunctionDecl(function))
    result = instance->get_templateDeclaration();
  return result != nullptr ? result : function;
}

std::vector<SgFunctionDeclaration *> calledFunctions(SgExpression *expression) {
  std::vector<SgFunctionDeclaration *> result;
  for (SgNode *node :
       NodeQuery::querySubTree(expression, V_SgFunctionCallExp)) {
    auto *call = isSgFunctionCallExp(node);
    // Clauses don't have the implicit conversions of conditions.
    if (call->get_source_syntax() == SgFunctionCallExp::e_implicit_conversion)
      continue;
    SgFunctionDeclaration *function = call->getAssociatedFunctionDeclaration();
    result.push_back(function != nullptr
                         ? isSgFunctionDeclaration(
                               templateOf(function)
                                   ->get_firstNondefiningDeclaration())
                         : nullptr);
  }
  return result;
}

std::vector<SgStringCodeUnitList> strings(SgExpression *expression) {
  std::vector<SgStringCodeUnitList> result;
  for (SgNode *node : NodeQuery::querySubTree(expression, V_SgStringVal))
    result.push_back(isSgStringVal(node)->get_value());
  return result;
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
    if (calledFunctions(discarded->get_operand()) !=
        calledFunctions(condition)) {
      failed = true;
      std::cerr << "line " << directive->get_file_info()->get_line()
                << ": the condition calls other functions\n";
    }
    if (strings(discarded->get_operand()) != strings(condition)) {
      failed = true;
      std::cerr << "line " << directive->get_file_info()->get_line()
                << ": the condition contains other strings\n";
    }
  }
  std::cout << openmp << " OpenMP and " << openacc << " OpenACC directives\n";
  return failed || openmp == 0 || openmp != openacc ? 1 : 0;
}
