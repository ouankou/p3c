
#include "AstNodes/Expression/ExpressionTypeClassification.h"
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

// The condition of an if or final clause
static SgExpression *buildTaskCondition(SgOmpTaskStatement *target,
                                        VariantT kind, int absent) {
  const auto clauses = getClause(target, kind);
  if (clauses.empty())
    return buildIntVal(absent);
  ROSE_ASSERT(clauses.size() == 1);
  auto *clause = isSgOmpExpressionClause(clauses.front());
  ROSE_ASSERT(clause != nullptr);
  ROSE_ASSERT(clause->get_expression() != nullptr);
  return copyExpression(clause->get_expression());
}

// The flags by which the runtime knows the type of a dependence
static int dependenceKind(SgOmpClause::omp_dependence_type_enum type) {
  switch (type) {
  case SgOmpClause::e_omp_depend_in:
    return 1;
  case SgOmpClause::e_omp_depend_out:
  case SgOmpClause::e_omp_depend_inout:
    return 3;
  case SgOmpClause::e_omp_depend_mutexinoutset:
    return 4;
  case SgOmpClause::e_omp_depend_inoutset:
    return 8;
  default:
    ROSE_ABORT();
  }
}

// The first element of an item of a depend clause.  An array section starts at
// its lower bound.
static SgExpression *buildDependenceStart(SgExpression *item) {
  auto *access = isSgPntrArrRefExp(item);
  if (access == nullptr)
    return copyExpression(item);
  SgExpression *index = access->get_rhs_operand();
  if (auto *section = isSgSubscriptExpression(index))
    index = section->get_lowerBound();
  SgExpression *array = isSgVarRefExp(access->get_lhs_operand())
                            ? copyExpression(access->get_lhs_operand())
                            : buildDependenceStart(access->get_lhs_operand());
  SgType *type = Rose::AST::referencedType(array->get_type());
  auto *arrayType = isSgArrayType(Rose::AST::unspelledType(type));
  return buildPntrArrRefExp(
      array, isSgNullExpression(index) ? buildIntVal(0) : copyExpression(index),
      arrayType != nullptr ? arrayType->get_base_type() : getElementType(type));
}

// Put the task into a block that first makes the list of its dependences:
//   {
//     void *dependences = 0;
//     rex_omp_add_dependence(&dependences, (const void *)&x, 1);
//     #pragma omp task ...
//   }
// Returns the argument for the list.
static SgExpression *insertTaskDependences(SgOmpTaskStatement *target) {
  const auto clauses = getClause(target, V_SgOmpDependClause);
  if (clauses.empty())
    return buildIntVal(0);
  SgBasicBlock *block = buildBasicBlock();
  replaceStatement(target, block, true);
  SgType *list_type = buildPointerType(buildVoidType());
  SgVariableDeclaration *list = buildVariableDeclaration(
      "__dependences_" + std::to_string(++gensym_counter), list_type,
      buildAssignInitializer(buildIntVal(0), list_type), block);
  appendStatement(list, block);
  for (SgOmpClause *node : clauses) {
    auto *clause = isSgOmpDependClause(node);
    const int kind = dependenceKind(clause->get_dependence_type());
    for (SgExpression *item : clause->get_variables()->get_expressions()) {
      auto *name = isSgVarRefExp(item);
      SgExpression *start = name != nullptr
                                ? buildClauseVariableValue(name->get_symbol())
                                : buildDependenceStart(item);
      SgExpression *address =
          buildAddressOfOp(start, buildAddressOfResultType(start->get_type()),
                           SgAddressOfOp::e_address_operand_object);
      SgExpression *list_reference = buildVarRefExp(list);
      appendStatement(
          buildFunctionCallStmt(
              "rex_omp_add_dependence", buildVoidType(),
              buildExprListExp(
                  buildAddressOfOp(list_reference, buildPointerType(list_type),
                                   SgAddressOfOp::e_address_operand_object),
                  buildCastExp(address, buildPointerType(
                                            buildConstType(buildVoidType()))),
                  buildIntVal(kind)),
              block),
          block);
    }
  }
  appendStatement(target, block);
  return buildVarRefExp(list);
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

  SgExpression *dependences = insertTaskDependences(target);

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

  SgExpression *parameter_if_clause =
      buildTaskCondition(target, V_SgOmpIfClause, 1);
  SgExpression *parameter_final =
      buildTaskCondition(target, V_SgOmpFinalClause, 0);

  SgExpression *parameter_untied =
      hasClause(target, V_SgOmpUntiedClause) ? buildIntVal(1) : buildIntVal(0);

  SgExprStatement *task_call;
  if (owned_capture) {
    auto *parameters = buildExprListExp(
        buildFunctionRefExp(outlined_func), parameter_data,
        buildFunctionRefExp(capture_cleanup), parameter_if_clause,
        parameter_untied, parameter_final, dependences);
    task_call = buildFunctionCallStmt("rex_omp_task_owned", buildVoidType(),
                                      parameters, task_scope);
  } else {
    auto *parameters = buildExprListExp(
        buildFunctionRefExp(outlined_func), parameter_data, buildIntVal(0),
        parameter_arg_size, parameter_arg_align, parameter_if_clause,
        parameter_untied, parameter_final, dependences);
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
