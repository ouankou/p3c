// The cancel and cancellation point constructs: a thread that finds the
// construct around it canceled leaves the code of that construct.
#include "sage3basic.h"

#include "omp_lowering.h"

#include "RoseAst.h"
#include "sageBuilder.h"
#include "sageInterface.h"

#include <functional>
#include <set>
#include <string>
#include <vector>

using namespace SageBuilder;
using namespace SageInterface;
using namespace OmpSupport;

namespace {

// What the runtime calls the constructs
enum CancelKind {
  kRegion = 1,
  kWorksharingLoop = 2,
  kSections = 3,
  kTasks = 4
};

CancelKind getKind(SgOmpExecStatement *directive) {
  if (hasClause(directive, V_SgOmpParallelClause))
    return kRegion;
  if (hasClause(directive, V_SgOmpForClause))
    return kWorksharingLoop;
  if (hasClause(directive, V_SgOmpSectionsClause))
    return kSections;
  ROSE_ASSERT(hasClause(directive, V_SgOmpTaskgroupClause));
  return kTasks;
}

bool isCancellation(SgNode *node) {
  return isSgOmpCancelStatement(node) != nullptr ||
         isSgOmpCancellationPointStatement(node) != nullptr;
}

bool isFunctionOfRegion(SgNode *node) {
  return isSgLambdaExp(node) != nullptr ||
         isSgClassDeclaration(node) != nullptr;
}

// The directives that can cancel a construct.  Those in nested constructs
// belong to these, but the loop of a taskloop directive is a part of its tasks.
std::vector<SgOmpExecStatement *>
findCancellations(SgStatement *construct, const std::set<CancelKind> &kinds) {
  std::vector<SgOmpExecStatement *> result;
  RoseAst tree(construct);
  for (auto node = tree.begin(); node != tree.end(); ++node) {
    if (isCancellation(*node) &&
        kinds.count(getKind(isSgOmpExecStatement(*node))) != 0)
      result.push_back(isSgOmpExecStatement(*node));
    const bool is_nested =
        *node != construct && isSgOmpExecStatement(*node) != nullptr &&
        isSgOmpSectionStatement(*node) == nullptr &&
        !(isSgOmpTaskloopStatement(*node) != nullptr && kinds.count(kTasks));
    if (is_nested || isFunctionOfRegion(*node))
      node.skipChildrenOnForward();
  }
  return result;
}

SgExpression *buildCall(const std::string &name,
                        const std::vector<SgExpression *> &arguments,
                        SgScopeStatement *scope) {
  return buildFunctionCallExp(name, buildIntType(), buildExprListExp(arguments),
                              scope);
}

SgStatement *buildCallStatement(const std::string &name,
                                SgExprListExp *arguments,
                                SgScopeStatement *scope) {
  return buildFunctionCallStmt(name, buildVoidType(), arguments, scope);
}

SgStatement *buildLeaveIf(SgExpression *is_canceled, SgStatement *leave) {
  return buildIfStmt(
      buildNotEqualOp(is_canceled, buildIntVal(0), exactLogicalResultType()),
      leave, nullptr);
}

// Leave if a directive cancels its construct, or if another thread has done so.
// A cancel directive whose condition does not hold still looks for that.
void replaceDirective(
    SgOmpExecStatement *directive, SgStatement *leave,
    const std::function<SgExpression *(bool requests)> &build_call) {
  SgExpression *is_canceled = nullptr;
  if (isSgOmpCancellationPointStatement(directive)) {
    is_canceled = build_call(false);
  } else {
    is_canceled = build_call(true);
    if (SgExpression *condition =
            getClauseExpression(directive, V_SgOmpIfClause))
      is_canceled = buildConditionalExp(copyExpression(condition), is_canceled,
                                        build_call(false), buildIntType());
  }
  replaceStatement(directive, buildLeaveIf(is_canceled, leave), true);
  retireConsumedOmpDirective(directive);
}

// The runtime remembers the requests for loops, sections and taskgroups.  A
// task also ends if the region around it has been canceled.
void replaceByRuntimeCall(SgOmpExecStatement *directive, SgStatement *leave) {
  SgScopeStatement *scope = directive->get_scope();
  replaceDirective(directive, leave, [&](bool requests) {
    if (!requests && getKind(directive) == kTasks)
      return buildCall("rex_omp_check_task", {}, scope);
    SgExpression *thread =
        buildCall(getKmpcRuntimeFunctionName("__kmpc_global_thread_num"),
                  {buildIntVal(0)}, scope);
    return buildCall(
        getKmpcRuntimeFunctionName(requests ? "__kmpc_cancel"
                                            : "__kmpc_cancellationpoint"),
        {buildIntVal(0), thread, buildIntVal(getKind(directive))}, scope);
  });
}

SgLabelStatement *appendExit(SgBasicBlock *block) {
  SgLabelStatement *label =
      buildLabelStatement("rex_canceled_" + std::to_string(++gensym_counter),
                          buildNullStatement(), block);
  appendStatement(label, block);
  return label;
}

// Put the body of a construct in a block of its own.  A jump to a label can't
// pass declarations of the block that contains the label.
SgBasicBlock *wrapBody(SgOmpBodyStatement *construct) {
  SgStatement *body = construct->get_body();
  SgBasicBlock *block = buildBasicBlock();
  replaceStatement(body, block, true);
  appendStatement(body, block);
  return block;
}

bool isLoop(SgNode *node) {
  return isSgOmpForStatement(node) != nullptr ||
         isSgOmpForSimdStatement(node) != nullptr;
}

bool isWorksharing(SgNode *node) {
  switch (node->variantT()) {
  case V_SgOmpForStatement:
  case V_SgOmpForSimdStatement:
  case V_SgOmpSectionsStatement:
  case V_SgOmpSingleStatement:
  case V_SgOmpScopeStatement:
    return true;
  default:
    return false;
  }
}

} // namespace

bool OmpSupport::canBeCanceled(SgStatement *construct) {
  return !findCancellations(construct, {kWorksharingLoop, kSections}).empty();
}

// All threads leave the region after the same barrier:
//   void *__cancellation1 = (void *)0;
//   #pragma omp parallel shared(__cancellation1)
//   {
//     rex_omp_enter_region(&__cancellation1);
//     {
//       ...
//       if (rex_omp_cancel_region() != 0)
//         goto rex_canceled_2;
//       ...
//       if (rex_omp_leave_at_barrier() != 0)
//         goto rex_canceled_2;
//       ...
//     }
//     rex_omp_leave_at_barrier();
//     rex_canceled_2:;
//     rex_omp_leave_region();
//   }
bool OmpSupport::cancelRegion(SgOmpParallelStatement *region) {
  const std::vector<SgOmpExecStatement *> cancellations =
      findCancellations(region, {kRegion});
  if (cancellations.empty())
    return false;
  std::vector<SgStatement *> barriers;
  std::vector<SgOmpClauseBodyStatement *> constructs;
  RoseAst tree(region->get_body());
  for (auto node = tree.begin(); node != tree.end(); ++node) {
    if (isSgOmpBarrierStatement(*node))
      barriers.push_back(isSgStatement(*node));
    if (isWorksharing(*node))
      constructs.push_back(isSgOmpClauseBodyStatement(*node));
    if (isSgOmpParallelStatement(*node) || isSgOmpTaskStatement(*node) ||
        isSgOmpTaskloopStatement(*node) || isFunctionOfRegion(*node))
      node.skipChildrenOnForward();
  }

  SgType *type = buildPointerType(buildVoidType());
  SgVariableDeclaration *state = buildVariableDeclaration(
      "__cancellation" + std::to_string(++gensym_counter), type,
      buildAssignInitializer(buildCastExp(buildIntVal(0), type), type),
      replaceByBlock(region));
  insertStatementBefore(region, state);
  addClauseVariable(getFirstInitializedName(state), region,
                    V_SgOmpSharedClause);
  SgBasicBlock *block = wrapBody(region);
  prependStatement(
      buildCallStatement("rex_omp_enter_region",
                         buildExprListExp(buildAddressOfOp(
                             buildVarRefExp(state), buildPointerType(type),
                             SgAddressOfOp::e_address_operand_object)),
                         block),
      block);
  appendStatement(
      buildExprStatement(buildCall("rex_omp_leave_at_barrier", {}, block)),
      block);
  SgLabelStatement *exit = appendExit(block);
  appendStatement(
      buildCallStatement("rex_omp_leave_region", buildExprListExp(), block),
      block);
  const auto build_check = [&](const char *name, SgScopeStatement *scope) {
    return buildLeaveIf(buildCall(name, {}, scope), buildGotoStatement(exit));
  };

  for (SgOmpExecStatement *directive : cancellations) {
    SgScopeStatement *scope = directive->get_scope();
    replaceDirective(directive, buildGotoStatement(exit), [&](bool requests) {
      return buildCall(requests ? "rex_omp_cancel_region"
                                : "rex_omp_check_region",
                       {}, scope);
    });
  }
  for (SgStatement *directive : barriers) {
    replaceStatement(
        directive,
        build_check("rex_omp_leave_at_barrier", directive->get_scope()), true);
    retireConsumedOmpDirective(directive);
  }
  for (SgOmpClauseBodyStatement *construct : constructs) {
    if (isSgBasicBlock(construct->get_parent()) == nullptr)
      replaceByBlock(construct);
    SgScopeStatement *scope = construct->get_scope();
    // The end of such a loop is a place where the threads look for a request,
    // also without a barrier.
    if (hasClause(construct, V_SgOmpNowaitClause) && isLoop(construct) &&
        copiesInAndOut(construct))
      insertStatementAfter(construct,
                           build_check("rex_omp_check_region", scope));
    if (hasClause(construct, V_SgOmpNowaitClause))
      continue;
    SgExpression *always = nullptr;
    SgOmpNowaitClause *nowait = new SgOmpNowaitClause(always);
    setOneSourcePositionForTransformation(nowait);
    addGeneratedOmpClause(construct, nowait);
    if (canBeCanceled(construct))
      insertStatementAfter(construct, buildEndOfCancellation(construct, scope));
    insertStatementAfter(construct,
                         build_check("rex_omp_leave_at_barrier", scope));
  }
  return true;
}

void OmpSupport::cancelTask(SgOmpTaskStatement *task) {
  const std::vector<SgOmpExecStatement *> cancellations =
      findCancellations(task, {kTasks});
  if (cancellations.empty())
    return;
  SgLabelStatement *exit = appendExit(wrapBody(task));
  for (SgOmpExecStatement *directive : cancellations)
    replaceByRuntimeCall(directive, buildGotoStatement(exit));
}

// The runtime reuses what it knows about a loop as soon as no thread asks for
// more iterations, so a thread takes the remaining ones and does nothing:
//   while (__kmpc_dispatch_next_4(...)) {
//     if (__canceled1 != 0)
//       goto rex_canceled_2;
//     for (...) {
//       if (__kmpc_cancel(0, tid, 2) != 0) {
//         __canceled1 = 1;
//         goto rex_canceled_2;
//       }
//       ...
//     }
//     rex_canceled_2:;
//   }
void OmpSupport::cancelWorksharing(SgStatement *code, SgWhileStmt *chunks,
                                   SgBasicBlock *block) {
  const std::vector<SgOmpExecStatement *> cancellations =
      findCancellations(code, {kWorksharingLoop, kSections});
  if (cancellations.empty())
    return;
  if (chunks == nullptr) {
    SgLabelStatement *exit = appendExit(block);
    for (SgOmpExecStatement *directive : cancellations)
      replaceByRuntimeCall(directive, buildGotoStatement(exit));
    return;
  }
  SgVariableDeclaration *canceled = buildVariableDeclaration(
      "__canceled" + std::to_string(++gensym_counter), buildIntType(),
      buildAssignInitializer(buildIntVal(0), buildIntType()), block);
  insertStatementBefore(chunks, canceled);
  SgBasicBlock *body = isSgBasicBlock(chunks->get_body());
  SgLabelStatement *exit = appendExit(body);
  for (SgOmpExecStatement *directive : cancellations) {
    replaceByRuntimeCall(
        directive,
        buildBasicBlock(
            buildAssignStatement(buildVarRefExp(canceled), buildIntVal(1)),
            buildGotoStatement(exit)));
  }
  prependStatement(
      buildLeaveIf(buildVarRefExp(canceled), buildGotoStatement(exit)), body);
}

SgStatement *
OmpSupport::buildEndOfCancellation(SgOmpClauseBodyStatement *construct,
                                   SgScopeStatement *scope) {
  return buildCallStatement(
      "rex_omp_end_cancellation",
      buildExprListExp(
          buildIntVal(isLoop(construct) ? kWorksharingLoop : kSections)),
      scope);
}

const char *OmpSupport::unsupportedCancellation(SgOmpExecStatement *directive) {
  if (!isCancellation(directive))
    return nullptr;
  SgNode *construct = directive->get_parent();
  while (construct != nullptr && isSgOmpExecStatement(construct) == nullptr &&
         isSgFunctionDefinition(construct) == nullptr)
    construct = construct->get_parent();
  bool matches = false;
  switch (getKind(directive)) {
  case kRegion:
    matches = isSgOmpParallelStatement(construct) != nullptr;
    break;
  case kWorksharingLoop:
    matches = isSgOmpForStatement(construct) != nullptr ||
              isSgOmpDistributeParallelForStatement(construct) != nullptr;
    break;
  case kSections:
    matches = isSgOmpSectionStatement(construct) != nullptr ||
              isSgOmpSectionsStatement(construct) != nullptr;
    break;
  default:
    matches = isSgOmpTaskStatement(construct) != nullptr ||
              isSgOmpTaskloopStatement(construct) != nullptr;
  }
  return matches ? nullptr : "a cancellation of this construct";
}
