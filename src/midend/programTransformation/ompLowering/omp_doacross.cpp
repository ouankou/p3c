// Loops with an `ordered(n)` clause, whose iterations wait for the ordered
// directives of earlier iterations.
#include "sage3basic.h"

#include "omp_lowering.h"

#include "RoseAst.h"
#include "sageBuilder.h"
#include "sageInterface.h"

#include <string>
#include <vector>

using namespace SageBuilder;
using namespace SageInterface;
using namespace OmpSupport;

namespace {

std::vector<SgOmpOrderedDependStatement *> findDirectives(SgNode *loop) {
  std::vector<SgOmpOrderedDependStatement *> result;
  RoseAst tree(loop);
  for (auto node = tree.begin(); node != tree.end(); ++node) {
    if (auto *directive = isSgOmpOrderedDependStatement(*node))
      result.push_back(directive);
    // Loops in a nested region have directives of their own.
    if (isSgOmpParallelStatement(*node) || isSgLambdaExp(*node) ||
        isSgClassDeclaration(*node))
      node.skipChildrenOnForward();
  }
  return result;
}

SgVariableDeclaration *declareArray(const std::string &name,
                                    const std::vector<SgExpression *> &values,
                                    SgScopeStatement *scope) {
  SgExprListExp *elements = buildExprListExp();
  for (SgExpression *value : values)
    elements->append_expression(buildCastExp(value, buildLongLongType()));
  SgType *type = buildArrayType(buildLongLongType(),
                                buildIntVal(static_cast<int>(values.size())));
  return buildVariableDeclaration(
      name + std::to_string(++gensym_counter), type,
      buildAggregateInitializer(
          elements, type,
          SgAggregateInitializer::e_aggregate_initializer_source_braced),
      scope);
}

} // namespace

// The runtime gets the bounds and the stride of each loop, whether the bounds
// are unsigned, and the values of the indices in an iteration:
//   long long __loops1[8] = {lower, upper, stride, 0, ...};
//   rex_omp_doacross_init(2, __loops1);
//   #pragma omp for
//   for (i = ...)
//     for (j = ...) {
//       { long long __iteration2[2] = {i - 1, j};
//         rex_omp_doacross_wait(2, __loops1, __iteration2); }
//       ...
//       { long long __iteration3[2] = {i, j};
//         rex_omp_doacross_post(2, __loops1, __iteration3); }
//     }
//   rex_omp_doacross_fini();
bool OmpSupport::lowerDoacross(SgOmpForStatement *target) {
  const std::vector<SgOmpOrderedDependStatement *> directives =
      findDirectives(target->get_body());
  const std::vector<SgForStatement *> loops = getAffectedForLoops(target);
  removeClause(target, V_SgOmpOrderedClause);
  if (directives.empty())
    return false;

  std::vector<SgExpression *> bounds;
  std::vector<SgInitializedName *> indices;
  for (SgForStatement *loop : loops) {
    CanonicalLoopHeader header;
    if (!isCanonicalForLoop(loop, header)) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[doacross]: loop=%p is not "
              "canonical\n",
              static_cast<void *>(loop));
      ROSE_ABORT();
    }
    const KmpcLoopBounds range = buildKmpcLoopBounds(header);
    bounds.insert(bounds.end(),
                  {range.lower, range.upper,
                   buildSignedStride(header.stride, header.increasing,
                                     buildLongLongType()),
                   buildIntVal(hasUnsignedCanonicalLoopTest(header))});
    indices.push_back(header.index);
  }
  SgBasicBlock *block = replaceByBlock(target);
  SgVariableDeclaration *ranges = declareArray("__loops", bounds, block);
  const auto build_call = [&](const std::string &name,
                              SgVariableDeclaration *iteration,
                              SgScopeStatement *scope) {
    SgExprListExp *arguments = buildExprListExp(
        buildIntVal(static_cast<int>(loops.size())), buildVarRefExp(ranges));
    if (iteration != nullptr)
      arguments->append_expression(buildVarRefExp(iteration));
    return buildFunctionCallStmt(name, buildVoidType(), arguments, scope);
  };
  insertStatementBefore(target, ranges);
  insertStatementBefore(target,
                        build_call("rex_omp_doacross_init", nullptr, block));
  insertStatementAfter(
      target, buildFunctionCallStmt("rex_omp_doacross_fini", buildVoidType(),
                                    buildExprListExp(), block));

  for (SgOmpOrderedDependStatement *directive : directives) {
    SgBasicBlock *calls = buildBasicBlock();
    replaceStatement(directive, calls, true);
    const auto append_call = [&](const std::string &name,
                                 const std::vector<SgExpression *> &iteration) {
      std::vector<SgExpression *> values;
      for (SgExpression *value : iteration)
        values.push_back(copyExpression(value));
      if (values.empty())
        for (SgInitializedName *index : indices)
          values.push_back(buildVarRefExp(index, calls));
      SgVariableDeclaration *vector =
          declareArray("__iteration", values, calls);
      appendStatement(vector, calls);
      appendStatement(build_call(name, vector, calls), calls);
    };
    for (SgOmpClause *clause : getOmpClauseList(directive)->get_clauses()) {
      SgExprListExp *iteration = nullptr;
      if (auto *depend = isSgOmpDependClause(clause)) {
        if (depend->get_dependence_type() == SgOmpClause::e_omp_depend_sink)
          iteration = depend->get_sink_vectors();
      } else if (auto *doacross = isSgOmpDoacrossClause(clause)) {
        if (doacross->get_kind() == SgOmpClause::e_omp_doacross_sink)
          iteration = doacross->get_expressions();
      }
      if (iteration == nullptr)
        append_call("rex_omp_doacross_post", {});
      else if (isSgOmpNameExpression(iteration->get_expressions().front()))
        // `omp_cur_iteration - 1`
        append_call("rex_omp_doacross_wait_previous", {});
      else
        append_call("rex_omp_doacross_wait", iteration->get_expressions());
    }
    retireConsumedOmpDirective(directive);
  }
  return true;
}
