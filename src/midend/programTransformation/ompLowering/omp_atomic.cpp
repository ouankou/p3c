// Atomic constructs of target regions.  A device has no runtime functions for
// them, but the compiler for the kernels has atomic operations for the types
// that a thread can load and store at once.

#include "omp_lowering.h"

#include "../partialRedundancyElimination/expressionTreeEqual.h"
#include "AstNodes/Expression/ExpressionTypeClassification.h"

#include "sage3basic.h"

#include "sageBuilder.h"

#include <algorithm>
#include <optional>
#include <string>

using namespace SageInterface;
using namespace SageBuilder;
using OmpSupport::withoutConversions;

namespace {

// What an atomic construct does. The expressions are the ones of the construct.
struct AtomicOperation {
  // The storage that is accessed atomically
  SgExpression *object = nullptr;
  // The statement that gives the object a new value, if there is one
  SgStatement *update = nullptr;
  // The assignment that stores the captured value elsewhere, and the part of it
  // that is the value
  SgStatement *capture = nullptr;
  SgExpression *captured_value = nullptr;
  bool captures_old_value = false;
};

SgExpression *getExpression(SgStatement *statement) {
  SgExprStatement *expression = isSgExprStatement(statement);
  return expression != nullptr ? expression->get_expression() : nullptr;
}

// The storage that an expression updates, or null
SgExpression *updatedObject(SgExpression *expression) {
  if (isSgPlusPlusOp(expression) || isSgMinusMinusOp(expression))
    return isSgUnaryOp(expression)->get_operand();
  if (isSgCompoundAssignOp(expression) || isSgAssignOp(expression))
    return isSgBinaryOp(expression)->get_lhs_operand();
  return nullptr;
}

std::vector<SgStatement *> getStatements(SgStatement *body) {
  std::vector<SgStatement *> statements;
  if (SgBasicBlock *block = isSgBasicBlock(body))
    statements = block->get_statements();
  else if (body != nullptr)
    statements.push_back(body);
  return statements;
}

// The storage that a statement updates.  A condition of the update is a part of
// it: if (x < value) x = value;
SgExpression *updatedObject(SgStatement *statement) {
  if (SgIfStmt *conditional = isSgIfStmt(statement)) {
    const auto statements = getStatements(conditional->get_true_body());
    return conditional->get_false_body() == nullptr && statements.size() == 1
               ? updatedObject(getExpression(statements.front()))
               : nullptr;
  }
  return updatedObject(getExpression(statement));
}

// Whether a statement assigns the value of an object to something else
bool reads(SgStatement *statement, SgExpression *object) {
  SgAssignOp *assignment = isSgAssignOp(getExpression(statement));
  return assignment != nullptr && object != nullptr &&
         isSameStorage(withoutConversions(assignment->get_rhs_operand()),
                       object);
}

std::optional<AtomicOperation> parseCapture(SgOmpAtomicStatement *directive) {
  const auto statements = getStatements(directive->get_body());
  AtomicOperation result;
  if (statements.size() == 1) {
    // value = ++x;
    SgAssignOp *assignment = isSgAssignOp(getExpression(statements.front()));
    if (assignment == nullptr)
      return std::nullopt;
    result.capture = statements.front();
    result.captured_value = assignment->get_rhs_operand();
    SgExpression *update = withoutConversions(result.captured_value);
    result.object = updatedObject(update);
    if (result.object == nullptr)
      return std::nullopt;
    SgUnaryOp *step = isSgUnaryOp(update);
    result.captures_old_value =
        step != nullptr && step->get_mode() == SgUnaryOp::postfix;
    return result;
  }
  if (statements.size() != 2)
    return std::nullopt;

  SgExpression *first = updatedObject(statements.front());
  SgExpression *second = updatedObject(statements.back());
  // { value = x; x = ...; } or { x = ...; value = x; }
  result.captures_old_value = reads(statements.front(), second);
  if (!result.captures_old_value && !reads(statements.back(), first))
    return std::nullopt;
  result.object = result.captures_old_value ? second : first;
  result.update =
      result.captures_old_value ? statements.back() : statements.front();
  result.capture =
      result.captures_old_value ? statements.front() : statements.back();
  result.captured_value =
      isSgAssignOp(getExpression(result.capture))->get_rhs_operand();
  return result;
}

std::optional<AtomicOperation> parse(SgOmpAtomicStatement *directive) {
  std::optional<AtomicOperation> result;
  if (OmpSupport::hasClause(directive, V_SgOmpCaptureClause)) {
    result = parseCapture(directive);
  } else {
    const auto statements = getStatements(directive->get_body());
    if (statements.size() != 1)
      return std::nullopt;
    result.emplace();
    if (OmpSupport::hasClause(directive, V_SgOmpReadClause)) {
      SgAssignOp *assignment = isSgAssignOp(getExpression(statements.front()));
      if (assignment == nullptr)
        return std::nullopt;
      result->capture = statements.front();
      result->captured_value = assignment->get_rhs_operand();
      result->object = withoutConversions(result->captured_value);
      result->captures_old_value = true;
    } else {
      result->update = statements.front();
      result->object = updatedObject(result->update);
    }
  }
  if (!result || result->object == nullptr)
    return std::nullopt;
  SgType *type = result->object->get_type()->stripType(
      SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_TYPEDEF_TYPE |
      SgType::STRIP_REFERENCE_TYPE);
  if (!isScalarType(type) || isSgTypeLongDouble(type))
    return std::nullopt;
  return result;
}

// The memory order of an atomic construct as the compiler numbers it
int getMemoryOrder(SgOmpAtomicStatement *directive) {
  enum { relaxed = 0, acquire = 2, release = 3, acq_rel = 4, seq_cst = 5 };
  int order = relaxed;
  if (OmpSupport::hasClause(directive, V_SgOmpSeqCstClause))
    order = seq_cst;
  else if (OmpSupport::hasClause(directive, V_SgOmpAcqRelClause))
    order = acq_rel;
  else if (OmpSupport::hasClause(directive, V_SgOmpAcquireClause))
    order = acquire;
  else if (OmpSupport::hasClause(directive, V_SgOmpReleaseClause))
    order = release;
  // The exchange also takes place if the comparison of the construct fails.
  for (SgOmpClause *clause :
       OmpSupport::getClause(directive, V_SgOmpFailClause)) {
    const auto failure = isSgOmpFailClause(clause)->get_memory_order();
    if (failure == SgOmpClause::e_omp_fail_memory_order_kind_seq_cst)
      order = seq_cst;
    else if (failure == SgOmpClause::e_omp_fail_memory_order_kind_acquire &&
             order != seq_cst)
      order = order == release || order == acq_rel ? acq_rel : acquire;
  }
  return order;
}

// The object in the copy of an update
struct UpdatedObject {
  SgExpression *object;
  // What the update assigns to.  Its address can have side effects, as in
  // a[i++] += 1, which make it differ from all other expressions.
  SgExpression *target;

  bool operator==(SgExpression *expression) const {
    return expression == target || isSameStorage(expression, object);
  }
};

std::vector<SgExpression *> findUses(SgNode *root,
                                     const UpdatedObject &updated) {
  std::vector<SgExpression *> uses;
  for (SgNode *node : NodeQuery::querySubTree(root, updated.object->variantT()))
    if (updated == isSgExpression(node))
      uses.push_back(isSgExpression(node));
  return uses;
}

// The largest parts of an expression that don't use the object, except
// constants
void findOperands(SgExpression *expression, const UpdatedObject &updated,
                  std::vector<SgExpression *> &operands) {
  if (findUses(expression, updated).empty()) {
    if (!isSgValueExp(withoutConversions(expression)))
      operands.push_back(expression);
  } else if (!(updated == expression)) {
    for (SgNode *child : expression->get_traversalSuccessorContainer())
      if (SgExpression *part = isSgExpression(child))
        findOperands(part, updated, operands);
  }
}

// The function of the runtime headers that compares two values of this type by
// their representations, or null
const char *representationComparison(SgType *type) {
  switch (type->stripType(SgType::STRIP_MODIFIER_TYPE |
                          SgType::STRIP_TYPEDEF_TYPE |
                          SgType::STRIP_REFERENCE_TYPE)
              ->variantT()) {
  case V_SgTypeFloat:
    return "rex_same_float";
  case V_SgTypeDouble:
    return "rex_same_double";
  case V_SgTypeLongDouble:
    return "rex_same_long_double";
  default:
    return nullptr;
  }
}

} // namespace

namespace OmpSupport {

void compareRepresentations(SgStatement *body) {
  std::vector<SgExpression *> updated;
  for (SgNode *node : NodeQuery::querySubTree(body, V_SgAssignOp))
    updated.push_back(isSgAssignOp(node)->get_lhs_operand());
  auto is_updated = [&](SgExpression *operand) {
    return std::any_of(updated.begin(), updated.end(), [&](SgExpression *e) {
      return isSameStorage(withoutConversions(operand), e);
    });
  };
  for (SgNode *node : NodeQuery::querySubTree(body, V_SgEqualityOp)) {
    auto *comparison = isSgEqualityOp(node);
    SgExpression *left = comparison->get_lhs_operand();
    SgExpression *right = comparison->get_rhs_operand();
    const char *name = representationComparison(left->get_type());
    if (name != nullptr && (is_updated(left) || is_updated(right)))
      replaceExpression(comparison, buildFunctionCallExp(
                                        name, buildIntType(),
                                        buildExprListExp(copyExpression(left),
                                                         copyExpression(right)),
                                        body->get_scope()));
  }
}

SgExpression *withoutConversions(SgExpression *expression) {
  while (SgCastExp *cast = isSgCastExp(expression)) {
    if (cast->get_cast_type() != SgCastExp::e_implicit_cast)
      break;
    expression = cast->get_operand();
  }
  return expression;
}

bool isSupportedKernelAtomic(SgOmpAtomicStatement *directive) {
  return parse(directive).has_value();
}

// An update repeats until no other thread changed the object in between:
//   T *object = &x;
//   T old_value, new_value;
//   __atomic_load(object, &old_value, order);
//   do {
//     new_value = old_value;
//     new_value += y;
//   } while (!__atomic_compare_exchange(object, &old_value, &new_value, ...));
void lowerKernelAtomic(SgOmpAtomicStatement *directive) {
  const std::optional<AtomicOperation> operation = parse(directive);
  ROSE_ASSERT(operation);
  const int order = getMemoryOrder(directive);
  enum { relaxed = 0, acquire = 2, release = 3, acq_rel = 4 };

  SgExpression *object = operation->object;
  SgType *type = Rose::AST::referencedType(object->get_type());
  SgType *value_type = type->stripType(SgType::STRIP_MODIFIER_TYPE);
  SgBasicBlock *block = replaceByBlock(directive);
  auto declare = [&](const char *name, SgType *variable_type,
                     SgExpression *value) {
    SgVariableDeclaration *declaration = buildVariableDeclaration(
        generateUniqueVariableName(block, name), variable_type,
        value != nullptr ? buildAssignInitializer(value, variable_type)
                         : nullptr,
        block);
    appendStatement(declaration, block);
    return declaration;
  };
  auto address_of = [](SgExpression *operand) {
    return buildAddressOfOp(operand,
                            buildAddressOfResultType(operand->get_type()),
                            SgAddressOfOp::e_address_operand_object);
  };
  auto address = [&](SgVariableDeclaration *variable) {
    return address_of(buildVarRefExp(variable));
  };
  auto call = [&](const char *name, SgType *result,
                  const std::vector<SgExpression *> &arguments) {
    return buildFunctionCallExp(name, result, buildExprListExp(arguments),
                                block);
  };

  SgVariableDeclaration *pointer = declare("object", buildPointerType(type),
                                           address_of(copyExpression(object)));
  SgVariableDeclaration *old_value = declare("old_value", value_type, nullptr);
  const bool is_write = hasClause(directive, V_SgOmpWriteClause);
  if (!is_write)
    appendStatement(
        buildExprStatement(call("__atomic_load", buildVoidType(),
                                {buildVarRefExp(pointer), address(old_value),
                                 buildIntVal(order == release   ? relaxed
                                             : order == acq_rel ? acquire
                                                                : order)})),
        block);

  // The statement that updates a copy of the object
  SgVariableDeclaration *new_value = nullptr;
  SgStatement *update = nullptr;
  if (operation->update != nullptr) {
    update = copyStatement(operation->update);
  } else if (updatedObject(withoutConversions(operation->captured_value))) {
    update = buildExprStatement(
        copyExpression(withoutConversions(operation->captured_value)));
  }
  if (update != nullptr) {
    new_value = declare("new_value", value_type, nullptr);
    const UpdatedObject updated{object, updatedObject(update)};
    ROSE_ASSERT(updated.target != nullptr);
    // The operands are evaluated once, also if the update repeats.
    std::vector<SgExpression *> operands;
    for (SgNode *node : NodeQuery::querySubTree(update, V_SgExprStatement))
      findOperands(isSgExprStatement(node)->get_expression(), updated,
                   operands);
    for (SgExpression *operand : operands) {
      SgType *operand_type = Rose::AST::referencedType(operand->get_type())
                                 ->stripType(SgType::STRIP_MODIFIER_TYPE);
      SgVariableDeclaration *value =
          declare("operand", operand_type, copyExpression(operand));
      replaceExpression(operand, buildVarRefExp(value));
    }
    for (SgExpression *use : findUses(update, updated))
      replaceExpression(use, buildVarRefExp(new_value));
  }

  if (is_write) {
    appendStatement(update, block);
    appendStatement(
        buildExprStatement(call(
            "__atomic_store", buildVoidType(),
            {buildVarRefExp(pointer), address(new_value), buildIntVal(order)})),
        block);
  } else if (update != nullptr) {
    SgBasicBlock *body =
        buildBasicBlock(buildAssignStatement(buildVarRefExp(new_value),
                                             buildVarRefExp(old_value)),
                        update);
    SgExpression *exchange =
        call("__atomic_compare_exchange", buildBoolType(),
             {buildVarRefExp(pointer), address(old_value), address(new_value),
              buildIntVal(0), buildIntVal(order), buildIntVal(relaxed)});
    appendStatement(
        buildDoWhileStmt(body, buildNotOp(exchange, buildBoolType())), block);
    if (hasClause(directive, V_SgOmpCompareClause))
      compareRepresentations(body);
  }

  if (operation->capture != nullptr) {
    SgStatement *capture = copyStatement(operation->capture);
    SgBinaryOp *assignment = isSgBinaryOp(getExpression(capture));
    replaceExpression(
        assignment->get_rhs_operand(),
        buildVarRefExp(operation->captures_old_value ? old_value : new_value));
    appendStatement(capture, block);
  }
  removeStatement(directive, false);
  retireConsumedOmpDirective(directive);
}

} // namespace OmpSupport
