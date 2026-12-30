#include "omp_lowering.h"

#include "sage3basic.h"

#include "sageBuilder.h"

#include <iostream>

using namespace SageBuilder;
using namespace SageInterface;

namespace {

// What an error directive does
struct ErrorAction {
  bool at_run_time = false;
  bool is_fatal = true;
  SgExpression *message = nullptr;
};

ErrorAction readErrorAction(SgOmpErrorStatement *directive) {
  ErrorAction action;
  for (SgOmpClause *clause : directive->get_clauses()) {
    if (auto *at = isSgOmpAtClause(clause))
      action.at_run_time = at->get_kind() == SgOmpClause::e_omp_at_execution;
    else if (auto *severity = isSgOmpSeverityClause(clause))
      action.is_fatal =
          severity->get_kind() == SgOmpClause::e_omp_severity_fatal;
    else if (auto *message = isSgOmpMessageClause(clause))
      action.message = message->get_expression();
  }
  return action;
}

// The compiler shows the message of an error directive.
void report(SgOmpErrorStatement *directive, const ErrorAction &action) {
  std::string message = "error directive";
  if (action.message != nullptr) {
    auto *text = isSgStringVal(OmpSupport::withoutConversions(action.message));
    if (text == nullptr)
      OmpSupport::failUnsupportedClause(
          directive, "a message for the compiler that is no string literal");
    const SgStringCodeUnitList &characters = text->get_value();
    message.assign(characters.begin(), characters.end());
  }
  const Sg_File_Info *position = directive->get_startOfConstruct();
  std::cerr << position->get_filenameString() << ':' << position->get_line()
            << ": " << (action.is_fatal ? "error: " : "warning: ") << message
            << std::endl;
  if (action.is_fatal)
    ROSE_ABORT();
}

} // namespace

void OmpSupport::lowerUtilityDirectives(SgSourceFile *file) {
  DeletionBatch consumed;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgOmpExecStatement)) {
    if (hasAuxiliaryOwner(node))
      continue;
    if (auto *assumption = isSgOmpAssumeStatement(node)) {
      replaceOmpDirectiveWithBody(assumption, "assume-body");
      continue;
    }
    if (auto *error = isSgOmpErrorStatement(node)) {
      const ErrorAction action = readErrorAction(error);
      if (action.at_run_time)
        continue;
      report(error, action);
    } else if (isSgOmpNothingStatement(node) == nullptr) {
      continue;
    }
    removeStatement(isSgStatement(node));
    retireConsumedOmpDirective(isSgStatement(node));
  }
}

void OmpSupport::transOmpError(SgOmpErrorStatement *directive) {
  const ErrorAction action = readErrorAction(directive);
  const Sg_File_Info *position = directive->get_startOfConstruct();
  // The form in which the runtime expects a position
  const std::string source = ";" + position->get_filenameString() + ";;" +
                             std::to_string(position->get_line()) + ";" +
                             std::to_string(position->get_col()) + ";;";
  SgExprListExp *arguments = buildExprListExp(
      buildStringVal(source), buildIntVal(action.is_fatal),
      action.message != nullptr ? copyExpression(action.message)
                                : buildStringVal("error directive"));
  replaceStatement(directive,
                   buildFunctionCallStmt("rex_omp_error", buildVoidType(),
                                         arguments, directive->get_scope()),
                   true);
  retireConsumedOmpDirective(directive);
}
