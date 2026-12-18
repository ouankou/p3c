
#include "Outliner.hh"

#include "omp_lowering.h"

#include "sage3basic.h"

#include "abiStuff.h"

#include "sageBuilder.h"

#include <string>

using namespace std;
using namespace Rose;
using namespace SageInterface;
using namespace SageBuilder;
using namespace OmpSupport;

static SgExpression *buildTaskIfClause(SgOmpTaskStatement *target) {
  const auto clauses = getClause(target, V_SgOmpIfClause);
  if (clauses.empty())
    return buildIntVal(1);
  ROSE_ASSERT(clauses.size() == 1);
  auto *clause = isSgOmpIfClause(clauses.front());
  ROSE_ASSERT(clause != nullptr);
  ROSE_ASSERT(clause->get_expression() != nullptr);
  return copyExpression(clause->get_expression());
}

static SgFunctionDeclaration *
buildTaskCaptureCleanup(SgFunctionDeclaration *outlined, SgType *capture_type,
                        SgStatement *task) {
  SgScopeStatement *scope = outlined->get_scope();
  SgNode *anchor = task;
  while (anchor->get_parent() != scope) {
    anchor = anchor->get_parent();
    ROSE_ASSERT(anchor != nullptr);
  }
  ROSE_ASSERT(isSgStatement(anchor) != nullptr);
  SgType *parameter_type = buildPointerType(buildVoidType());
  const SgName name(outlined->get_name().getString() + "_destroy");
  auto *parameters = buildFunctionParameterList(
      buildInitializedName("capture", parameter_type));
  auto *canonical_parameters = buildSemanticFunctionParameterList(parameters);
  auto *canonical = buildNondefiningFunctionDeclaration(
      function_declaration_ownership::semanticAuxiliary(), name,
      buildVoidType(), canonical_parameters, scope);
  auto *cleanup = buildDefiningFunctionDeclaration(
      function_declaration_ownership::sourceLexicalBefore(
          scope, isSgStatement(anchor)),
      name, buildVoidType(), parameters, scope, false, canonical, nullptr,
      false);
  auto *body = cleanup->get_definition()->get_body();
  auto *capture = buildVarRefExp(parameters->get_args().front(), body);
  auto *typed_capture =
      buildCastExp(capture, capture_type, SgCastExp::e_static_cast);
  appendStatement(
      buildExprStatement(buildDeleteExp(typed_capture, false, false, nullptr)),
      body);
  return cleanup;
}

static void transOmpTaskForC(SgOmpTaskStatement *target) {
  ROSE_ASSERT(target != NULL);
  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);

  AttachedPreprocessingInfoType save_buf1, save_buf2;
  cutPreprocessingInfo(target, PreprocessingInfo::before, save_buf1);
  cutPreprocessingInfo(target, PreprocessingInfo::after, save_buf2);

  std::string wrapper_name;
  ASTtools::VarSymSet_t syms;
  ASTtools::VarSymSet_t pdSyms3;
  SgFunctionDeclaration *outlined_func =
      generateOutlinedTask(target, wrapper_name, syms, pdSyms3, false);
  ROSE_ASSERT(outlined_func != NULL);

  SgScopeStatement *task_scope = target->get_scope();
  ROSE_ASSERT(task_scope != NULL);

  SgExpression *parameter_data = NULL;
  SgExpression *parameter_arg_size = NULL;
  SgExpression *parameter_arg_align = NULL;
  size_t parameter_count = syms.size();
  const bool owned_capture =
      SageInterface::is_Cxx_language() && parameter_count != 0;
  SgFunctionDeclaration *capture_cleanup = nullptr;
  if (parameter_count == 0) {
    parameter_data = buildIntVal(0);
    parameter_arg_size = buildIntVal(0);
    parameter_arg_align = buildIntVal(0);
  } else {
    SgVarRefExp *data_ref = buildVarRefExp(wrapper_name, task_scope);
    ROSE_ASSERT(data_ref != NULL);
    if (owned_capture) {
      ROSE_ASSERT(isSgPointerType(data_ref->get_type()) != nullptr);
      parameter_data = data_ref;
      capture_cleanup =
          buildTaskCaptureCleanup(outlined_func, data_ref->get_type(), target);
    } else {
      parameter_data = buildAddressOfOp(
          data_ref, buildAddressOfResultType(data_ref->get_type()),
          SgAddressOfOp::e_address_operand_object);
      parameter_arg_size =
          buildSizeOfOp(data_ref->get_type(),
                        SageInterface::requireTargetSizeType(task_scope));
      parameter_arg_align =
          buildAlignOfOp(data_ref->get_type(),
                         SageInterface::requireTargetSizeType(task_scope));
    }
  }

  SgExpression *parameter_if_clause = buildTaskIfClause(target);

  SgExpression *parameter_untied =
      hasClause(target, V_SgOmpUntiedClause) ? buildIntVal(1) : buildIntVal(0);

  SgExprStatement *task_call;
  if (owned_capture) {
    auto *parameters =
        buildExprListExp(buildFunctionRefExp(outlined_func), parameter_data,
                         buildFunctionRefExp(capture_cleanup),
                         parameter_if_clause, parameter_untied);
    task_call = buildFunctionCallStmt("rex_omp_task_owned", buildVoidType(),
                                      parameters, task_scope);
  } else {
    auto *parameters = buildExprListExp(buildFunctionRefExp(outlined_func),
                                        parameter_data, buildIntVal(0),
                                        parameter_arg_size, parameter_arg_align,
                                        parameter_if_clause, parameter_untied);
    task_call = buildFunctionCallStmt("XOMP_task", buildVoidType(), parameters,
                                      task_scope);
  }
  SageInterface::replaceStatement(target, task_call, true);

  pastePreprocessingInfo(task_call, PreprocessingInfo::before, save_buf1);
  pastePreprocessingInfo(task_call, PreprocessingInfo::after, save_buf2);
}

//! Translate omp task
void OmpSupport::transOmpTask(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpTaskStatement *target = isSgOmpTaskStatement(node);
  ROSE_ASSERT(target != NULL);

  transOmpTaskForC(target);
  retireConsumedOmpDirective(target);
}
