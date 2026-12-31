// A function can use its constants where the language needs a constant:
//   const int count = 2;
//   #pragma omp parallel
//   { int values[count]; clear<count>(values); }
// The outlined function gets variables from outside as parameters, which are no
// constants.  So before a region is outlined, the uses that only read a
// constant of the function get its initializer instead:
//   { int values[2]; clear<2>(values); }
#include "sage3basic.h"

#include "Outliner.hh"

#include <map>
#include <unordered_set>
#include <vector>

namespace {

bool isNumber(SgType *type) {
  return SageInterface::isScalarType(type) ||
         isSgEnumType(type->stripTypedefsAndModifiers());
}

// The initializer of a variable that has one value
SgExpression *initialValue(SgInitializedName *variable) {
  SgInitializer *initializer = variable->get_initializer();
  if (auto *assignment = isSgAssignInitializer(initializer))
    return assignment->get_operand();
  if (auto *braces = isSgAggregateInitializer(initializer)) {
    const SgExpressionPtrList &values =
        braces->get_initializers()->get_expressions();
    return values.size() == 1 ? values.front() : nullptr;
  }
  return nullptr;
}

// Do these operators compute a number from the values of their operands?
bool isArithmetic(SgNode *node) {
  switch (node->variantT()) {
  case V_SgMinusOp:
  case V_SgUnaryAddOp:
  case V_SgNotOp:
  case V_SgBitComplementOp:
  case V_SgAddOp:
  case V_SgSubtractOp:
  case V_SgMultiplyOp:
  case V_SgDivideOp:
  case V_SgModOp:
  case V_SgLshiftOp:
  case V_SgRshiftOp:
  case V_SgBitAndOp:
  case V_SgBitOrOp:
  case V_SgBitXorOp:
  case V_SgAndOp:
  case V_SgOrOp:
  case V_SgEqualityOp:
  case V_SgNotEqualOp:
  case V_SgLessThanOp:
  case V_SgLessOrEqualOp:
  case V_SgGreaterThanOp:
  case V_SgGreaterOrEqualOp:
    return true;
  default:
    return false;
  }
}

bool isReadingConversion(SgNode *node) {
  auto *conversion = isSgCastExp(node);
  return conversion != nullptr &&
         conversion->get_semantic_conversion_kind() ==
             SgCastExp::e_semantic_conversion_LValueToRValue;
}

// The constant that the source writes as this expression
SgValueExp *writtenConstant(SgExpression *written) {
  auto *value = isSgValueExp(written->get_parent());
  return value != nullptr && value->get_originalExpressionTree() == written
             ? value
             : nullptr;
}

// Does this use only read a variable?  Expressions that depend on template
// parameters, and those of clauses, don't have the conversion.
bool readsValue(SgVarRefExp *use) {
  if (writtenConstant(use) != nullptr)
    return true;
  SgNode *user = use->get_parent();
  if (isSgTemplateArgument(user))
    // A static variable can also be the argument for a parameter like
    // `const int &variable`.
    return !SageInterface::isStatic(
        use->get_symbol()->get_declaration()->get_declaration());
  return user != nullptr && (isReadingConversion(user) || isArithmetic(user) ||
                             isSgOmpExpressionClause(user));
}

bool namesVariables(SgExpression *expression) {
  return expression != nullptr &&
         !NodeQuery::querySubTree(expression, V_SgVarRefExp).empty();
}

// Does a type depend on a variable, like int[count] or decltype(variable)?
bool dependsOnVariables(SgType *type) {
  for (SgType *part : type->getInternalTypes()) {
    auto *array = isSgArrayType(part);
    auto *of_operand = isSgDeclType(part);
    auto *of_expression = isSgTypeOfType(part);
    if ((array != nullptr && array->get_is_variable_length_array()) ||
        (of_operand != nullptr &&
         namesVariables(of_operand->get_base_expression())) ||
        (of_expression != nullptr &&
         namesVariables(of_expression->get_base_expression())))
      return true;
  }
  return false;
}

// The bound of an array or the argument of a template that a variable is a part
// of.  Null if the AST doesn't have its value.
SgValueExp *evaluatedExpression(SgVarRefExp *use) {
  for (SgNode *node = use; isSgExpression(node); node = node->get_parent())
    if (isSgArrayType(node->get_parent()) ||
        isSgTemplateArgument(node->get_parent()))
      return isSgExpression(node)->get_originalExpressionTree() != nullptr
                 ? isSgValueExp(node)
                 : nullptr;
  return nullptr;
}

class ConstantUses {
public:
  explicit ConstantUses(const std::vector<SgStatement *> &regions)
      : regions(regions.begin(), regions.end()) {
    for (SgStatement *region : regions)
      for (SgNode *around = region->get_parent(); around != nullptr;
           around = around->get_parent())
        scopes.insert(around);
  }

  void replace() {
    SageInterface::DeletionBatch replaced;
    // The initializers can use other constants.
    while (replaceConstants())
      ;
    useEvaluatedExpressions();
  }

private:
  // Does this name a variable of a function that a region in its scope can use?
  bool isLocal(SgVarRefExp *use) {
    const SgVariableSymbol *symbol = use->get_symbol();
    return symbol != nullptr &&
           scopes.count(symbol->get_declaration()->get_scope()) != 0 &&
           SageInterface::getEnclosingFunctionDefinition(
               symbol->get_declaration()) != nullptr;
  }

  // Types and local declarations can move with a region that uses them.
  bool isUsedByRegion(SgVarRefExp *use) {
    SgNode *const scope = use->get_symbol()->get_declaration()->get_scope();
    for (SgNode *node = use; node != scope; node = node->get_parent())
      if (node == nullptr || isSgType(node) || isSgTemplateArgument(node) ||
          isSgClassDefinition(node) || isSgEnumDeclaration(node) ||
          regions.count(isSgStatement(node)) != 0)
        return true;
    return false;
  }

  bool replaceConstants() {
    std::vector<SgVarRefExp *> uses;
    VariantVector kind(V_SgVarRefExp);
    for (SgNode *node : NodeQuery::queryMemoryPool(kind)) {
      auto *use = isSgVarRefExp(node);
      if (readsValue(use) && isLocal(use) &&
          isConstant(use->get_symbol()->get_declaration()) &&
          isUsedByRegion(use))
        uses.push_back(use);
    }
    for (SgVarRefExp *use : uses)
      replace(use);
    return !uses.empty();
  }

  // A bound can use a constant that has no simple initializer:
  //   constexpr std::array<int, 2> sizes = {3, 4};
  //   int values[sizes.size()];
  void useEvaluatedExpressions() {
    std::unordered_set<SgValueExp *> values;
    VariantVector kind(V_SgVarRefExp);
    for (SgNode *node : NodeQuery::queryMemoryPool(kind)) {
      auto *use = isSgVarRefExp(node);
      SgValueExp *value = isLocal(use) ? evaluatedExpression(use) : nullptr;
      if (value != nullptr)
        values.insert(value);
    }
    for (SgValueExp *value : values) {
      SgExpression *written = value->get_originalExpressionTree();
      value->set_originalExpressionTree(nullptr);
      written->set_parent(nullptr);
      SageInterface::discardAST(written);
    }
  }

  bool isConstant(SgInitializedName *variable) {
    const auto known = constants.find(variable);
    if (known != constants.end())
      return known->second;
    // An initializer can name its own variable.
    constants[variable] = false;
    auto *declaration = isSgVariableDeclaration(variable->get_declaration());
    SgType *type = variable->get_type();
    SgExpression *value = initialValue(variable);
    // In C, only constexpr makes a variable a constant.
    return constants[variable] = declaration != nullptr && value != nullptr &&
                                 isNumber(type) &&
                                 !SageInterface::isVolatileType(type) &&
                                 (declaration->get_is_constexpr() ||
                                  (SageInterface::is_Cxx_language() &&
                                   SageInterface::isConstType(type))) &&
                                 isConstantExpression(value);
  }

  // Computes the expression the same value everywhere, without a call?
  bool isConstantExpression(SgExpression *expression) {
    if (auto *use = isSgVarRefExp(expression))
      return isConstant(use->get_symbol()->get_declaration());
    if (isSgValueExp(expression))
      return true;
    if (auto *size = isSgSizeOfOp(expression))
      return size->get_operand_expr() != nullptr
                 ? hasKnownSize(size)
                 : !dependsOnVariables(size->get_operand_type());
    if (auto *alignment = isSgAlignOfOp(expression))
      return alignment->get_operand_expr() == nullptr &&
             !dependsOnVariables(alignment->get_operand_type());
    if (auto *conversion = isSgCastExp(expression))
      return isNumber(conversion->get_type()) &&
             isConstantExpression(conversion->get_operand());
    if (auto *choice = isSgConditionalExp(expression))
      return isConstantExpression(choice->get_conditional_exp()) &&
             isConstantExpression(choice->get_true_exp()) &&
             isConstantExpression(choice->get_false_exp());
    if (!isArithmetic(expression))
      return false;
    if (auto *operation = isSgBinaryOp(expression))
      return isConstantExpression(operation->get_lhs_operand()) &&
             isConstantExpression(operation->get_rhs_operand());
    return isConstantExpression(isSgUnaryOp(expression)->get_operand());
  }

  // sizeof values
  static bool hasKnownSize(SgSizeOfOp *size) {
    auto *array = isSgArrayType(size->get_operand_expr()->get_type());
    return size->get_evaluated_value() &&
           (array == nullptr || array->get_index() != nullptr);
  }

  // The initializer of a constant, for an expression elsewhere
  SgExpression *valueOf(SgInitializedName *variable) {
    SgExpression *initial = initialValue(variable);
    SgExpression *value;
    auto *conversion = isSgCastExp(initial);
    if (conversion != nullptr &&
        conversion->cast_type() == SgCastExp::e_implicit_cast &&
        !isReadingConversion(conversion)) {
      // const long count = 2;  The declaration converts the value.
      SgType *type = conversion->get_type();
      value = SageBuilder::buildCastExp(
          SageInterface::copyExpression(conversion->get_operand()), type,
          SgCastExp::e_C_style_cast, conversion->get_semantic_conversion_kind(),
          SgCastExp::e_value_category_prvalue, {}, type);
    } else {
      value = SageInterface::copyExpression(initial);
      if (!isSgValueExp(value) && !isSgCastExp(value))
        value->set_need_paren(true);
    }
    // The size of a variable is the size of its type.
    for (SgSizeOfOp *size :
         SageInterface::querySubTree<SgSizeOfOp>(value, V_SgSizeOfOp))
      if (SgExpression *operand = size->get_operand_expr()) {
        SgSizeOfOp *of_type = SageBuilder::buildSizeOfOp(
            operand->get_type()->stripType(SgType::STRIP_REFERENCE_TYPE |
                                           SgType::STRIP_RVALUE_REFERENCE_TYPE),
            size->get_type(), size->get_operator_kind(),
            size->get_evaluated_value());
        if (size == value)
          value = of_type;
        else
          SageInterface::replaceExpression(size, of_type, true);
        SageInterface::discardAST(size);
      }
    return value;
  }

  void replace(SgVarRefExp *use) {
    SgExpression *value = valueOf(use->get_symbol()->get_declaration());
    // Types can be shared, so their expressions belong to no place in a file.
    if (SageInterface::hasSemanticOnlyFrontendSourcePosition(use)) {
      SageInterface::removeSourcePositions(value);
      for (SgExpression *part :
           SageInterface::querySubTree<SgExpression>(value, V_SgExpression))
        SageBuilder::initializeSemanticExpressionSourceProvenance(part);
    }
    SgNode *user = use->get_parent();
    if (SgValueExp *constant = writtenConstant(use)) {
      constant->set_originalExpressionTree(nullptr);
      use->set_parent(nullptr);
      SageInterface::discardAST(use);
      constant->set_originalExpressionTree(value);
      value->set_parent(constant);
      return;
    }
    SageInterface::replaceExpression(use, value);
    if (isReadingConversion(user))
      isSgCastExp(user)->set_semantic_conversion_kind(
          SgCastExp::e_semantic_conversion_NoOp);
  }

  std::unordered_set<SgStatement *> regions;
  // Everything around the regions
  std::unordered_set<SgNode *> scopes;
  std::map<SgInitializedName *, bool> constants;
};

} // namespace

void Outliner::useConstantValues(const std::vector<SgStatement *> &regions) {
  if (!regions.empty())
    ConstantUses(regions).replace();
}
