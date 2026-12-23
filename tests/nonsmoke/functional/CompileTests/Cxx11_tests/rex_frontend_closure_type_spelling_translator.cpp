#include "rose.h"

#include <sstream>

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);
  ROSE_ASSERT(frontendExitStatus(project) == 0);
  project->skipfinalCompileStep(true);

  // Every declaration of the lambda's closure class records the spelling
  // Clang gives the closure type, which names the lambda's position.
  VariantVector lambda_variants(V_SgLambdaExp);
  std::vector<SgNode *> lambdas = NodeQuery::queryMemoryPool(lambda_variants);
  ROSE_ASSERT(lambdas.size() == 1);
  SgLambdaExp *lambda = isSgLambdaExp(lambdas.front());
  ROSE_ASSERT(lambda != nullptr);
  Sg_File_Info *position = lambda->get_startOfConstruct();
  std::ostringstream spelling;
  spelling << "(lambda at " << position->get_filenameString() << ":"
           << position->get_line() << ":" << position->get_col() << ")";
  SgClassDeclaration *closure = lambda->get_lambda_closure_class();
  ROSE_ASSERT(closure != nullptr && closure->get_class_type() ==
                                        SgClassDeclaration::e_lambda_closure);
  for (SgDeclarationStatement *declaration :
       {closure->get_firstNondefiningDeclaration(),
        closure->get_definingDeclaration()}) {
    SgClassDeclaration *class_declaration = isSgClassDeclaration(declaration);
    ROSE_ASSERT(class_declaration != nullptr &&
                class_declaration->get_closure_type_spelling() ==
                    spelling.str());
  }

  // rex_make's instantiation returns rex_box<closure>, which the source never
  // writes: that expression is written with the closure type's spelling.
  const std::string written = "rex_box<" + spelling.str() + ">{f}";
  size_t returns = 0;
  VariantVector return_variants(V_SgReturnStmt);
  for (SgNode *node : NodeQuery::queryMemoryPool(return_variants)) {
    SgReturnStmt *statement = isSgReturnStmt(node);
    SgFunctionDeclaration *function =
        SageInterface::getEnclosingFunctionDeclaration(statement);
    if (isSgTemplateInstantiationFunctionDecl(function) == nullptr) {
      continue;
    }
    ROSE_ASSERT(statement->get_expression() != nullptr);
    ROSE_ASSERT(statement->get_expression()->unparseToString() == written);
    ++returns;
  }
  ROSE_ASSERT(returns == 1);
  return 0;
}
