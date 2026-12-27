// The taskloop construct: tasks that run parts of a loop
#include "sage3basic.h"

#include "omp_lowering.h"

#include "sageBuilder.h"
#include "sageInterface.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace SageBuilder;
using namespace SageInterface;
using namespace OmpSupport;

namespace {

// Declares variables ahead of a taskloop directive.
class GeneratedVariables {
  SgStatement *directive;
  std::string suffix;

public:
  GeneratedVariables(SgStatement *directive_)
      : directive(directive_), suffix("_" + std::to_string(++gensym_counter)) {}

  std::string name(const std::string &prefix) const { return prefix + suffix; }

  SgVariableDeclaration *declare(const std::string &prefix,
                                 SgExpression *value) const {
    SgType *type = buildLongLongType();
    SgVariableDeclaration *variable = buildVariableDeclaration(
        name(prefix), type, buildAssignInitializer(value, type),
        directive->get_scope());
    insertStatementBefore(directive, variable);
    return variable;
  }
};

SgExpression *buildAddress(SgVariableDeclaration *variable) {
  SgExpression *reference = buildVarRefExp(variable);
  return buildAddressOfOp(reference, buildPointerType(reference->get_type()),
                          SgAddressOfOp::e_address_operand_object);
}

SgExpression *takeSize(SgOmpClauseBodyStatement *directive, VariantT kind) {
  SgExpression *size = getClauseExpression(directive, kind);
  return size != nullptr ? copyExpression(size) : buildIntVal(0);
}

bool isReferenced(SgStatement *region, SgInitializedName *variable) {
  const auto references = NodeQuery::querySubTree(region, V_SgVarRefExp);
  return std::any_of(references.begin(), references.end(), [&](SgNode *node) {
    return isSgVarRefExp(node)->get_symbol()->get_declaration() == variable;
  });
}

// The clauses hold for all tasks, whose bodies can change the variables that
// their expressions use.
void evaluateOnce(SgOmpClauseBodyStatement *directive, VariantT kind,
                  const GeneratedVariables &generated,
                  const std::string &prefix) {
  for (SgOmpClause *clause : getClause(directive, kind)) {
    SgExpression *expression =
        isSgOmpExpressionClause(clause)->get_expression();
    SgExpression *value = copyExpression(expression);
    if (kind != V_SgOmpPriorityClause)
      value = buildConditionalExp(value, buildIntVal(1), buildIntVal(0),
                                  buildIntType());
    replaceExpression(expression,
                      buildVarRefExp(generated.declare(prefix, value)));
  }
}

bool hasStrictSize(SgOmpClauseBodyStatement *directive) {
  for (SgOmpClause *clause : getClause(directive, V_SgOmpGrainsizeClause))
    return isSgOmpGrainsizeClause(clause)->get_modifier() ==
           SgOmpClause::e_omp_grainsize_modifier_strict;
  return false;
}

} // namespace

// Replace
//   #pragma omp taskloop grainsize(8) lastprivate(x)
//   for (int i = 0; i < n; i++)
//     ...
// by
//   {
//     long long __lower = 0;
//     long long __upper = n - 1;
//     long long __stride = 1;
//     long long __tasks =
//         rex_omp_taskloop_tasks(__lower, __upper, __stride, 1, 0, 8, 0, 0);
//     #pragma omp taskgroup
//     for (long long __task = 0; __task < __tasks; __task++)
//       #pragma omp task
//       {
//         int __is_last = rex_omp_taskloop_part(__task, __tasks, 0, &__lower,
//                                               &__upper, __stride, 1, 0);
//         #pragma omp taskloop lastprivate(x)
//         for (int i = __lower; i <= __upper; i++)
//           ...
//       }
//   }
// The directive that is left stands for one part of the iterations.
void OmpSupport::createLoopTasks(SgOmpTaskloopStatement *taskloop) {
  for (SgInitializedName *variable :
       collectClauseVariables(taskloop, V_SgOmpLastprivateClause))
    if (isInClauseVariableList(variable, taskloop, V_SgOmpFirstprivateClause))
      failUnsupportedClause(
          taskloop, "a firstprivate and lastprivate variable of a taskloop");

  SgBasicBlock *block = replaceByBlock(taskloop);
  patchUpPrivateVariables(taskloop);
  if (hasClause(taskloop, V_SgOmpCollapseClause))
    transOmpCollapse(taskloop);
  SgForStatement *loop = requireExactAssociatedForLoop(
      taskloop, taskloop->get_body(), AssociatedLoopPathContract::Worksharing,
      "taskloop");
  CanonicalLoopHeader header;
  if (!isCanonicalForLoop(loop, header)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[taskloop]: loop=%p is not canonical\n",
            static_cast<void *>(loop));
    ROSE_ABORT();
  }

  // The tasks run with the bounds that the loop has here.
  const GeneratedVariables generated(taskloop);
  const KmpcLoopBounds bounds = buildKmpcLoopBounds(header);
  const bool is_unsigned = hasUnsignedCanonicalLoopTest(header);
  SgType *step_type = buildLongLongType();
  if (is_unsigned)
    step_type = buildUnsignedLongLongType();
  SgExpression *step =
      buildSignedStride(header.stride, header.increasing, step_type);
  SgVariableDeclaration *lower = generated.declare("__lower", bounds.lower);
  SgVariableDeclaration *upper = generated.declare("__upper", bounds.upper);
  SgVariableDeclaration *stride = generated.declare("__stride", step);
  setLoopLowerBound(loop, buildVarRefExp(lower));
  setCanonicalForLoopInclusiveComparison(loop, header.increasing);
  setLoopUpperBound(loop, buildVarRefExp(upper));
  setLoopStride(loop, buildVarRefExp(stride));

  evaluateOnce(taskloop, V_SgOmpIfClause, generated, "__if");
  evaluateOnce(taskloop, V_SgOmpFinalClause, generated, "__final");
  evaluateOnce(taskloop, V_SgOmpPriorityClause, generated, "__priority");
  const bool is_strict = hasStrictSize(taskloop);
  SgVariableDeclaration *size =
      generated.declare("__size", takeSize(taskloop, V_SgOmpGrainsizeClause));
  SgVariableDeclaration *tasks = generated.declare(
      "__tasks", buildFunctionCallExp(
                     "rex_omp_taskloop_tasks", buildLongLongType(),
                     buildExprListExp(
                         buildVarRefExp(lower), buildVarRefExp(upper),
                         buildVarRefExp(stride), buildIntVal(header.increasing),
                         buildIntVal(is_unsigned), buildVarRefExp(size),
                         takeSize(taskloop, V_SgOmpNumTasksClause),
                         buildIntVal(is_strict)),
                     block));
  SgVariableDeclaration *task_number =
      generated.declare("__task", buildIntVal(0));

  // for (; __task < __tasks; __task++)
  SgBasicBlock *creation = buildBasicBlock();
  SgForStatement *task_loop = buildForStatement(
      buildNullStatement(),
      buildExprStatement(buildLessThanOp(buildVarRefExp(task_number),
                                         buildVarRefExp(tasks),
                                         exactLogicalResultType())),
      buildPlusPlusOp(buildVarRefExp(task_number), buildLongLongType(),
                      SgUnaryOp::postfix),
      creation);
  SgStatement *replacement = task_loop;
  if (!hasClause(taskloop, V_SgOmpNogroupClause)) {
    auto *group =
        new SgOmpTaskgroupStatement(nullptr, nullptr, new SgOmpClauseList());
    initializeDirective(group, task_loop, taskloop);
    replacement = group;
  }
  replaceStatement(taskloop, replacement, true);

  SgBasicBlock *part = buildBasicBlock();
  auto *task = new SgOmpTaskStatement(nullptr, nullptr, new SgOmpClauseList());
  initializeDirective(task, part, taskloop);
  appendStatement(task, creation);
  SgVariableDeclaration *is_last = buildVariableDeclaration(
      generated.name("__is_last"), buildIntType(),
      buildAssignInitializer(
          buildFunctionCallExp(
              "rex_omp_taskloop_part", buildIntType(),
              buildExprListExp(
                  buildVarRefExp(task_number), buildVarRefExp(tasks),
                  is_strict ? static_cast<SgExpression *>(buildVarRefExp(size))
                            : buildIntVal(0),
                  buildAddress(lower), buildAddress(upper),
                  buildVarRefExp(stride), buildIntVal(header.increasing),
                  buildIntVal(is_unsigned)),
              part),
          buildIntType()),
      part);
  appendStatement(is_last, part);
  appendStatement(taskloop, part);

  SgInitializedNamePtrList firstprivate;
  for (SgStatement *statement : block->get_statements())
    if (auto *declaration = isSgVariableDeclaration(statement))
      for (SgInitializedName *variable : declaration->get_variables())
        if (isReferenced(part, variable))
          firstprivate.push_back(variable);
  initializeTaskDataEnvironment(task, taskloop, firstprivate, {});

  for (VariantT kind :
       {V_SgOmpGrainsizeClause, V_SgOmpNumTasksClause, V_SgOmpNogroupClause})
    removeClause(taskloop, kind);
  for (SgOmpClause *clause :
       SgOmpClausePtrList(getOmpClauseList(taskloop)->get_clauses())) {
    switch (clause->variantT()) {
    case V_SgOmpPrivateClause:
    case V_SgOmpLastprivateClause:
    case V_SgOmpReductionClause:
    case V_SgOmpInReductionClause:
      break;
    default:
      getOmpClauseList(taskloop)->remove_clause(clause);
      getOmpClauseList(task)->append_clause(clause);
    }
  }
}

// The declaration ahead of the directive tells whether the task runs the last
// iterations.
void OmpSupport::transOmpTaskloop(SgNode *node) {
  auto *target = isSgOmpTaskloopStatement(node);
  ROSE_ASSERT(target != nullptr);
  auto *is_last = isSgVariableDeclaration(getPreviousStatement(target, false));
  ROSE_ASSERT(is_last != nullptr);
  replaceByRegion(target, is_last);
}
