#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "rose.h"

#include <iostream>
#include <string>

// Every function of the input returns a comparison or a negation of its own
// return type.

namespace {

SgExpression *withoutImplicitCasts(SgExpression *expression) {
  auto *cast = isSgCastExp(expression);
  return cast != nullptr && cast->isCompilerGenerated()
             ? withoutImplicitCasts(cast->get_operand())
             : expression;
}

} // namespace

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr && frontendExitStatus(project) == 0);
  const std::string file = project->get_fileList().front()->getFileName();
  size_t checked = 0;
  bool failed = false;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgReturnStmt)) {
    if (node->get_file_info()->get_filenameString() != file)
      continue;
    auto *function = SageInterface::getEnclosingFunctionDeclaration(node);
    SgExpression *expression =
        withoutImplicitCasts(isSgReturnStmt(node)->get_expression());
    SgType *type = Rose::AST::unspelledType(expression->get_type());
    SgType *expected =
        Rose::AST::unspelledType(function->get_type()->get_return_type());
    if (!SageInterface::isEquivalentType(type, expected)) {
      failed = true;
      std::cerr << function->get_name().getString() << " returns "
                << type->get_mangled() << " instead of "
                << expected->get_mangled() << '\n';
    }
    ++checked;
  }
  std::cout << checked << " expressions\n";
  return failed || checked != 13 ? 1 : backend(project);
}
