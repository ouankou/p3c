// Loops whose indices are pointers, iterators or values whose type depends on a
// template parameter. The runtime counts with integers, so these loops get an
// index that is the number of an iteration.
#include "sage3basic.h"

#include "omp_lowering.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sageBuilder.h"
#include "sageInterface.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace SageBuilder;
using namespace SageInterface;
using namespace OmpSupport;

namespace {

SgType *plainType(SgInitializedName *variable) {
  return Rose::AST::unspelledType(
      Rose::AST::referencedType(variable->get_type()));
}

bool isDeclaredInHeader(SgForStatement *loop) {
  return isSgVariableDeclaration(loop->get_init_stmt().front()) != nullptr;
}

bool isReferenced(SgNode *root, SgInitializedName *variable) {
  const auto references = NodeQuery::querySubTree(root, V_SgVarRefExp);
  return std::any_of(references.begin(), references.end(), [&](SgNode *node) {
    return isSgVarRefExp(node)->get_symbol()->get_declaration() == variable;
  });
}

// Values for the loops of a directive can be computed ahead of the last of
// these directives. Nothing can be between a directive and the loops that
// another one transforms, or between the parts of a combined directive.
std::vector<SgOmpBodyStatement *> partsAround(SgOmpBodyStatement *directive) {
  while (hasAssociatedLoops(directive->get_parent()))
    directive = isSgOmpBodyStatement(directive->get_parent());
  std::vector<SgOmpBodyStatement *> parts{directive};
  while (auto *outer = isSgOmpBodyStatement(parts.back()->get_parent())) {
    if (!outer->get_source_form_is_combined())
      break;
    parts.push_back(outer);
  }
  // The values live until the loops end.
  auto *block = isSgBasicBlock(parts.back()->get_parent());
  if (block == nullptr || block->get_statements().back() != parts.back())
    replaceByBlock(parts.back());
  return parts;
}

// The runtime needs the number of iterations of all associated loops before the
// first one starts.
bool dependsOnOuterLoop(const std::vector<SgForStatement *> &loops) {
  for (size_t inner = 1; inner < loops.size(); ++inner)
    for (size_t outer = 0; outer < inner; ++outer)
      for (SgNode *part :
           {static_cast<SgNode *>(loops[inner]->get_for_init_stmt()),
            static_cast<SgNode *>(loops[inner]->get_test()),
            static_cast<SgNode *>(loops[inner]->get_increment())})
        if (isReferenced(part, getLoopIndexVariable(loops[outer])))
          return true;
  return false;
}

// Whether the program can use the index after the loop
bool hasResult(SgOmpBodyStatement *construct, SgInitializedName *index) {
  return isSgOmpTileStatement(construct) != nullptr ||
         isSgOmpUnrollStatement(construct) != nullptr ||
         isInClauseVariableList(index, isSgOmpClauseBodyStatement(construct),
                                V_SgOmpLastprivateClause);
}

SgExpression *withoutImplicitCasts(SgExpression *expression) {
  for (auto *cast = isSgCastExp(expression);
       cast != nullptr && cast->get_cast_type() == SgCastExp::e_implicit_cast;
       cast = isSgCastExp(expression))
    expression = cast->get_operand();
  return expression;
}

// The built-in operator for the call of an operator function, or null
SgExpression *buildOperator(SgExpression *expression) {
  auto *call = isSgFunctionCallExp(withoutImplicitCasts(expression));
  if (call == nullptr || !call->get_uses_operator_syntax())
    return nullptr;
  const auto copy_operand = [](SgExpression *operand) {
    SgExpression *inner = withoutImplicitCasts(operand);
    if (SgExpression *operation = buildOperator(inner))
      return operation;
    return copyExpression(isSgVarRefExp(inner) ? inner : operand);
  };
  std::vector<SgExpression *> operands;
  if (auto *member = isSgDotExp(call->get_function()))
    operands.push_back(copy_operand(member->get_lhs_operand()));
  for (SgExpression *argument : call->get_args()->get_expressions())
    operands.push_back(copy_operand(argument));
  const std::string name =
      call->getAssociatedFunctionSymbol()->get_name().getString();
  SgType *type = operands.front()->get_type();
  if (name == "operator++" || name == "operator--") {
    // The second operand tells `it++` from `++it`.
    if (operands.size() == 2)
      discardAST(operands[1]);
    if (name == "operator++")
      return buildPlusPlusOp(operands[0], type, SgUnaryOp::prefix);
    return buildMinusMinusOp(operands[0], type, SgUnaryOp::prefix);
  }
  SgType *truth = exactLogicalResultType();
  if (operands.size() == 2) {
    if (name == "operator<")
      return buildLessThanOp(operands[0], operands[1], truth);
    if (name == "operator<=")
      return buildLessOrEqualOp(operands[0], operands[1], truth);
    if (name == "operator>")
      return buildGreaterThanOp(operands[0], operands[1], truth);
    if (name == "operator>=")
      return buildGreaterOrEqualOp(operands[0], operands[1], truth);
    if (name == "operator!=")
      return buildNotEqualOp(operands[0], operands[1], truth);
    if (name == "operator=")
      return buildAssignOp(operands[0], operands[1], type);
    if (name == "operator+=")
      return buildPlusAssignOp(operands[0], operands[1], type);
    if (name == "operator-=")
      return buildMinusAssignOp(operands[0], operands[1], type);
    if (name == "operator+")
      return buildAddOp(operands[0], operands[1], type);
    if (name == "operator-")
      return buildSubtractOp(operands[0], operands[1], type);
  }
  for (SgExpression *operand : operands)
    discardAST(operand);
  return nullptr;
}

// Replaces a range-based loop. The iterations have to begin with its variable.
//   auto &&__range_1 = values;
//   ...
//   for (auto __it_1 = __range_1.begin(); __it_1 != __range_1.end(); ++__it_1)
void replaceRangeLoop(SgRangeBasedForStatement *loop, SgStatement *place,
                      SgBasicBlock *iteration) {
  const std::string suffix = "_" + std::to_string(++gensym_counter);
  SgInitializedName *old_range =
      getFirstInitializedName(loop->get_range_declaration());
  SgVariableDeclaration *range = buildVariableDeclaration(
      "__range" + suffix, old_range->get_type(),
      isSgInitializer(copyExpression(old_range->get_initializer())),
      place->get_scope());
  insertStatementBefore(place, range);
  // A temporary object lives as long as the variable that refers to it.
  for (SgNode *node : NodeQuery::querySubTree(range, V_SgExpression)) {
    auto *part = isSgExpression(node);
    if (part->get_materialized_lifetime_owner() == old_range)
      part->set_semantic_wrapper_mask(part->get_semantic_wrapper_mask(),
                                      part->get_bound_temporary_destructor(),
                                      part->get_materialized_storage_duration(),
                                      getFirstInitializedName(range));
  }

  // Only the instances of a template know what the functions `begin` and `end`
  // are if the type of the range depends on a parameter.
  SgVariableDeclaration *old_begin = loop->get_begin_declaration();
  SgType *type = old_begin != nullptr
                     ? getFirstInitializedName(old_begin)->get_type()
                     : Rose::AST::referencedType(old_range->get_type());
  const auto build_bound = [&](SgVariableDeclaration *bound,
                               const char *function) -> SgExpression * {
    if (bound != nullptr)
      return copyExpression(
          isSgAssignInitializer(
              getFirstInitializedName(bound)->get_initializer())
              ->get_operand());
    return buildFunctionCallExp(function, type,
                                buildExprListExp(buildVarRefExp(range)),
                                place->get_scope());
  };

  // The parts of the new loop need its scope.
  SgStatement *body = loop->get_loop_body();
  replaceStatement(body, buildBasicBlock());
  SgForStatement *result = buildForStatement(nullptr, buildNullStatement(),
                                             buildIntVal(0), buildBasicBlock());
  replaceStatement(loop, result, true);
  replaceStatement(result->get_loop_body(), body);
  SgVariableDeclaration *iterator = buildVariableDeclaration(
      "__it" + suffix, type,
      buildAssignInitializer(build_bound(old_begin, "rex_omp_begin"), type),
      result);
  replaceStatement(result->get_init_stmt().front(), iterator);
  replaceStatement(result->get_test(),
                   buildExprStatement(buildNotEqualOp(
                       buildVarRefExp(iterator),
                       build_bound(loop->get_end_declaration(), "rex_omp_end"),
                       exactLogicalResultType())));
  replaceExpression(
      result->get_increment(),
      buildPlusPlusOp(buildVarRefExp(iterator), type, SgUnaryOp::prefix));

  SgVariableDeclaration *element = loop->get_iterator_declaration();
  SgInitializedName *variable = getFirstInitializedName(element);
  if (variable->get_initializer() == nullptr) {
    SgType *element_type = Rose::AST::referencedType(variable->get_type());
    variable->set_initializer(buildAssignInitializer(
        buildPointerDerefExp(buildVarRefExp(iterator), element_type),
        element_type));
    variable->get_initializer()->set_parent(variable);
  } else {
    SageInterface::replaceVariableReferences(getFirstVarSym(old_begin),
                                             getFirstVarSym(iterator), loop);
  }
  SageInterface::replaceVariableReferences(
      getFirstVarSym(loop->get_range_declaration()), getFirstVarSym(range),
      result);
  moveVariableDeclaration(element, iteration);
  discardAST(loop);
}

} // namespace

// A range-based loop can be the loop of a directive, and `collapse` can combine
// it with others.
void OmpSupport::replaceRangeLoops(SgSourceFile *file) {
  for (auto *directive : SageInterface::querySubTree<SgOmpBodyStatement>(
           file, V_SgOmpBodyStatement)) {
    if (!hasAssociatedLoops(directive) &&
        (leafConstructs(directive) & (kDistribute | kFor | kLoop)) == 0)
      continue;
    std::vector<SgStatement *> loops;
    bool has_range = false;
    SgStatement *body = directive->get_body();
    for (size_t depth = countAssociatedLoops(directive);
         depth > 0 && body != nullptr;) {
      if (auto *block = isSgBasicBlock(body)) {
        const SgStatementPtrList &statements = block->get_statements();
        body = statements.size() == 1 ? statements.front() : nullptr;
      } else if (auto *attributed = isSgAttributedStatement(body)) {
        body = attributed->get_statement();
      } else if (auto *loop = isSgForStatement(body)) {
        loops.push_back(loop);
        body = loop->get_loop_body();
        --depth;
      } else if (auto *range = isSgRangeBasedForStatement(body)) {
        loops.push_back(range);
        has_range = true;
        body = range->get_loop_body();
        --depth;
      } else {
        break;
      }
    }
    if (!has_range)
      continue;

    // The ranges are evaluated ahead of all loops.
    for (SgStatement *loop : loops)
      if (auto *range = isSgRangeBasedForStatement(loop))
        for (SgNode *reference : NodeQuery::querySubTree(
                 range->get_range_declaration(), V_SgVarRefExp))
          if (SgInitializedName *variable =
                  isSgVarRefExp(reference)->get_symbol()->get_declaration();
              isAncestor(loops.front(), variable) &&
              !isAncestor(range, variable))
            failUnsupportedClause(directive,
                                  "a loop over a range that depends on another "
                                  "loop of the directive");
    SgStatement *place = partsAround(directive).back();
    SgBasicBlock *iteration = buildBasicBlock();
    if (auto *loop = isSgForStatement(loops.back()))
      body = loop->get_loop_body();
    else
      body = isSgRangeBasedForStatement(loops.back())->get_loop_body();
    replaceStatement(body, iteration, true);
    appendStatement(body, iteration);
    // Each variable is put ahead of the others.
    for (auto loop = loops.rbegin(); loop != loops.rend(); ++loop)
      if (auto *range = isSgRangeBasedForStatement(*loop))
        replaceRangeLoop(range, place, iteration);
  }
}

// A loop over iterators calls functions, as in `it != v.end()`. Such a loop
// gets another header, so this one can have the form of the other loops.
void OmpSupport::useBuiltInOperators(SgForStatement *loop) {
  std::vector<SgExpression *> parts{loop->get_test_expr(),
                                    loop->get_increment()};
  if (auto *start = isSgExprStatement(loop->get_init_stmt().front()))
    parts.push_back(start->get_expression());
  for (SgExpression *part : parts)
    if (SgExpression *operation = buildOperator(part))
      replaceExpression(part, operation);
}

bool OmpSupport::canUseVectors(SgOmpClauseBodyStatement *directive) {
  const std::vector<SgForStatement *> loops = getAffectedForLoops(directive);
  for (SgForStatement *loop : loops) {
    useBuiltInOperators(loop);
    normalizeAssociatedForLoopTest(loop);
    CanonicalLoopHeader header;
    if (isIteratorForLoop(loop, header))
      return false;
    if (loop == loops.back() && isCanonicalForLoop(loop, header) &&
        (!header.increasing || !header.adds_stride ||
         (header.stride != nullptr &&
          positiveIntegralConstant(header.stride) != 1)))
      return false;
  }
  return true;
}

void OmpSupport::returnIndices(SgOmpClauseBodyStatement *directive) {
  for (SgForStatement *loop : getAffectedForLoops(directive)) {
    SgInitializedName *index = getLoopIndexVariable(loop);
    if (isInClauseVariableList(index, directive, V_SgOmpLinearClause))
      failUnsupportedClause(directive,
                            "a linear clause for the index of a loop");
    if (!isDeclaredInHeader(loop) &&
        !isInClauseVariableList(index, directive, V_SgOmpPrivateClause))
      addClauseVariable(index, directive, V_SgOmpLastprivateClause);
  }
}

// The program computes the pointers in each iteration (rex_kmp.h has functions
// for iterators and for values of a type that depends on a template parameter):
//   int *__first_1 = a;
//   long long __count_1 = rex_omp_steps(a + n - __first_1, 2);
//   #pragma omp for
//   for (long long __number_1 = 0; __number_1 < __count_1; __number_1++) {
//     int *p = __first_1 + __number_1 * 2;
//     ...
//   }
void OmpSupport::numberPointerLoops(
    SgOmpBodyStatement *directive, const std::vector<SgForStatement *> &loops) {
  std::vector<std::pair<SgForStatement *, CanonicalLoopHeader>> pointer_loops;
  for (SgForStatement *loop : loops) {
    CanonicalLoopHeader header;
    SgInitializedName *index = getLoopIndexVariable(loop);
    if (isIteratorForLoop(loop, header))
      pointer_loops.push_back({loop, header});
    else if (index != nullptr && isIteratorOrDependentType(index->get_type()))
      failUnsupportedClause(directive, "this form of a loop over iterators");
  }
  if (pointer_loops.empty())
    return;
  if (dependsOnOuterLoop(loops))
    failUnsupportedClause(directive,
                          "a loop over pointers or iterators whose bounds "
                          "depend on another loop of the directive");
  if ((leafConstructs(directive) & kTarget) != 0)
    failUnsupportedClause(directive,
                          "a loop over pointers or iterators on a device");
  if (auto *clauses = isSgOmpClauseBodyStatement(directive))
    if (SgExpression *count =
            getClauseExpression(clauses, V_SgOmpOrderedClause);
        count != nullptr && isSgNullExpression(count) == nullptr)
      failUnsupportedClause(directive, "a loop over pointers or iterators "
                                       "whose iterations wait for each other");

  const std::vector<SgOmpBodyStatement *> parts = partsAround(directive);
  SgOmpBodyStatement *construct = parts.front();
  SgStatement *place = parts.back();

  SgStatement *body = loops.back()->get_loop_body();
  SgBasicBlock *iteration = buildBasicBlock();
  replaceStatement(body, iteration, true);
  appendStatement(body, iteration);

  SgType *number = buildLongLongType();
  for (const auto &[loop, header] : pointer_loops) {
    SgInitializedName *index = header.index;
    auto *index_symbol =
        isSgVariableSymbol(index->get_symbol_from_symbol_table());
    SgType *type = plainType(index);
    const bool is_pointer = isSgPointerType(type) != nullptr;
    const bool is_increasing = header.increasing;
    const std::string suffix = "_" + std::to_string(++gensym_counter);
    const auto declare = [&](const std::string &name, SgType *variable_type,
                             SgExpression *value, SgScopeStatement *scope) {
      return buildVariableDeclaration(
          name + suffix, variable_type,
          buildAssignInitializer(value, variable_type), scope);
    };
    const auto declare_ahead = [&](const std::string &name,
                                   SgType *variable_type, SgExpression *value) {
      SgVariableDeclaration *variable =
          declare(name, variable_type, value, place->get_scope());
      insertStatementBefore(place, variable);
      for (SgOmpBodyStatement *part : parts) {
        VariantT sharing = V_SgOmpSharedClause;
        if (isSgOmpTaskloopStatement(part))
          sharing = V_SgOmpFirstprivateClause;
        else if ((leafConstructs(part) & (kTeams | kParallel)) == 0)
          continue;
        addClauseVariable(getFirstInitializedName(variable),
                          isSgOmpClauseBodyStatement(part), sharing);
      }
      return variable;
    };
    SgVariableDeclaration *first = declare_ahead(
        "__first", typeForNewOwner(type), copyExpression(header.lower));
    const auto call = [&](const char *name, SgType *result,
                          const std::vector<SgExpression *> &arguments) {
      return buildFunctionCallExp(name, result, buildExprListExp(arguments),
                                  place->get_scope());
    };
    // The size of a step, whatever its direction is.  It can have a type that
    // depends on a template parameter.
    SgExpression *step =
        header.stride != nullptr ? copyExpression(header.stride) : nullptr;
    if (step != nullptr && header.adds_stride != is_increasing)
      step = buildMinusOp(step, step->get_type(), SgUnaryOp::prefix);
    if (step != nullptr && !isIntegralConstantExpression(step)) {
      SgType *step_type =
          is_pointer ? number
                     : static_cast<SgType *>(buildUnsignedLongLongType());
      step = buildVarRefExp(declare_ahead("__step", step_type, step));
    }
    const auto copy_step = [&] {
      return step != nullptr ? copyExpression(step) : buildIntVal(1);
    };
    SgExpression *low = buildVarRefExp(first);
    SgExpression *high = copyExpression(header.upper);
    if (!is_increasing)
      std::swap(low, high);
    SgExpression *count = nullptr;
    if (!is_pointer) {
      count = call("rex_omp_count", number,
                   {low, high, copy_step(), buildIntVal(header.inclusive)});
    } else {
      count = buildSubtractOp(high, low, number);
      if (header.inclusive)
        count = buildAddOp(count, buildIntVal(1), number);
      if (step != nullptr)
        count = call("rex_omp_steps", number, {count, copy_step()});
    }
    SgVariableDeclaration *iterations = declare_ahead("__count", number, count);

    SgVariableDeclaration *iteration_number =
        declare("__number", number, buildIntVal(0), loop);
    // The element that a number of steps leads to
    const auto build_element = [&](SgExpression *from,
                                   SgExpression *steps) -> SgExpression * {
      if (!is_pointer) {
        if (!is_increasing)
          steps = buildMinusOp(steps, number, SgUnaryOp::prefix);
        return call("rex_omp_element", type, {from, steps, copy_step()});
      }
      if (step != nullptr)
        steps = buildMultiplyOp(steps, copy_step(), number);
      return is_increasing
                 ? static_cast<SgExpression *>(buildAddOp(from, steps, type))
                 : buildSubtractOp(from, steps, type);
    };
    const auto build_index = [&] {
      return build_element(buildVarRefExp(first),
                           buildVarRefExp(iteration_number));
    };
    auto *declaration = isSgVariableDeclaration(loop->get_init_stmt().front());
    if (declaration != nullptr)
      moveVariableDeclaration(declaration, iteration);
    // A moved declaration leaves an empty statement.
    SgStatement *head = loop->get_init_stmt().front();
    replaceStatement(head, iteration_number);
    if (declaration != nullptr) {
      SgInitializer *start = index->get_initializer();
      index->set_initializer(buildAssignInitializer(build_index(), type));
      index->get_initializer()->set_parent(index);
      start->set_parent(nullptr);
      discardAST(start);
    } else if (hasResult(construct, index)) {
      // After the last iteration, the index has the value of the next one.
      SgVariableDeclaration *element =
          declare("__" + index->get_name().getString(), typeForNewOwner(type),
                  build_index(), iteration);
      SageInterface::replaceVariableReferences(
          index_symbol, getFirstVarSym(element), iteration);
      SgExpression *next =
          build_element(buildVarRefExp(element), buildIntVal(1));
      prependStatement(buildAssignStatement(buildVarRefExp(index_symbol), next),
                       iteration);
      prependStatement(element, iteration);
      // Without iterations, the loops of other directives set it, too.
      auto *clauses = isSgOmpClauseBodyStatement(construct);
      if (clauses == nullptr ||
          !isInClauseVariableList(index, clauses, V_SgOmpLastprivateClause))
        insertStatementBefore(place,
                              buildAssignStatement(buildVarRefExp(index_symbol),
                                                   buildVarRefExp(first)));
    } else {
      prependStatement(
          buildAssignStatement(buildVarRefExp(index_symbol), build_index()),
          iteration);
      addClauseVariable(index, isSgOmpClauseBodyStatement(construct),
                        V_SgOmpPrivateClause);
    }
    discardAST(head);

    replaceExpression(loop->get_test_expr(),
                      buildLessThanOp(buildVarRefExp(iteration_number),
                                      buildVarRefExp(iterations),
                                      exactLogicalResultType()));
    replaceExpression(loop->get_increment(),
                      buildPlusPlusOp(buildVarRefExp(iteration_number), number,
                                      SgUnaryOp::postfix));
  }
}
