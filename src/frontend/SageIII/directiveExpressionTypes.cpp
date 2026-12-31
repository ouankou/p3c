#include "sage3basic.h"

#include "directiveExpressionTypes.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "argumentConversions.h"
#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <utility>

namespace {

[[noreturn]] void fail(const char *category, const std::string &detail) {
  std::cerr << "REX_OMP_AST_INVARIANT[" << category << "]: " << detail << '\n';
  ROSE_ABORT();
}

[[noreturn]] void fail(const std::string &detail) {
  fail("sage-expression-type", "C/C++ " + detail);
}

bool isKnown(SgType *type) {
  return type != nullptr && isSgTypeUnknown(type) == nullptr &&
         isSgTypeDefault(type) == nullptr;
}

SgType *requireType(SgExpression *expression, const std::string &role) {
  SgType *type = expression != nullptr ? expression->get_type() : nullptr;
  if (!isKnown(type))
    fail(role + " has no type");
  return type;
}

bool isVector(SgType *type) {
  return Rose::AST::isVectorType(Rose::AST::referencedType(type));
}

bool isInteger(SgType *type) {
  if (isVector(type))
    return false;
  type = DirectiveExpressionTypes::valueType(type);
  return type->isIntegerType() || isSgEnumType(type) != nullptr;
}

bool isArithmetic(SgType *type) {
  return isInteger(type) ||
         (!isVector(type) &&
          DirectiveExpressionTypes::valueType(type)->isFloatType());
}

bool isNullPointer(SgType *type) {
  return isSgTypeNullptr(DirectiveExpressionTypes::valueType(type)) != nullptr;
}

bool isScalar(SgType *type) {
  return isArithmetic(type) || isNullPointer(type) ||
         DirectiveExpressionTypes::decayedPointerType(type) != nullptr;
}

bool isCondition(SgType *type) {
  return isScalar(type) || SageInterface::convertsToCondition(type);
}

// Whether C++ calls an operator of a class for it
bool isObject(SgType *type) {
  return SageInterface::is_Cxx_language() &&
         isSgClassType(DirectiveExpressionTypes::valueType(type)) != nullptr;
}

// The type that arithmetic uses for an operand of the type
SgType *operandType(SgExpression *operand, SgType *type) {
  SgType *promoted = promotedBitField(operand);
  return promoted != nullptr ? promoted : type;
}

// The type of conditions
SgType *truthType() {
  if (SageInterface::is_C_language())
    return SageBuilder::buildIntType();
  return SageBuilder::buildBoolType();
}

// The common type of two pointers, or of a pointer and a null pointer constant.
// Null if there is none.
SgType *commonPointerType(SgType *lhs, SgType *rhs, SgNode *directive) {
  SgPointerType *left = DirectiveExpressionTypes::decayedPointerType(lhs);
  SgPointerType *right = DirectiveExpressionTypes::decayedPointerType(rhs);
  if (left == nullptr || right == nullptr) {
    SgType *other = left == nullptr ? lhs : rhs;
    if (!isInteger(other) && !isNullPointer(other))
      return nullptr;
    return left == nullptr ? right : left;
  }
  return compositePointerType(left, right, directive);
}

SgType *elementType(SgType *type) {
  SgPointerType *pointer = DirectiveExpressionTypes::decayedPointerType(type);
  if (pointer == nullptr)
    fail("array-section-base",
         "expected a pointer or array type, got " +
             DirectiveExpressionTypes::valueType(type)->class_name());
  if (!isKnown(pointer->get_base_type()))
    fail("array or pointer has elements without a type");
  return pointer->get_base_type();
}

// The type of an operation with the elements of a vector. The other operand can
// be a number.
SgType *typeOfVectors(DirectiveExpressionTypes::Operator operation, SgType *lhs,
                      SgType *rhs) {
  if (isObject(lhs) || isObject(rhs) ||
      (isVector(lhs) && isVector(rhs) &&
       !SageInterface::differOnlyInQualifiers(Rose::AST::referencedType(lhs),
                                              Rose::AST::referencedType(rhs))))
    fail("operation with a vector has another type of operand");
  if (operation == SgFunctionCallExp::e_binary_comma)
    return rhs;
  if (operation == SgFunctionCallExp::e_binary_assign)
    return lhs;
  switch (builtInOperator(operation).value_or(BuiltInOperator::equality)) {
  case BuiltInOperator::step:
  case BuiltInOperator::add_assign:
  case BuiltInOperator::multiply_assign:
  case BuiltInOperator::integer_assign:
    return lhs;
  case BuiltInOperator::plus:
  case BuiltInOperator::minus:
  case BuiltInOperator::complement:
  case BuiltInOperator::add:
  case BuiltInOperator::subtract:
  case BuiltInOperator::multiply_or_divide:
  case BuiltInOperator::integer:
    return Rose::AST::unqualifiedValueType(
        Rose::AST::referencedType(isVector(lhs) ? lhs : rhs));
  default:
    fail("comparison or logical operation has a vector as its operand");
  }
}

} // namespace

SgType *DirectiveExpressionTypes::valueType(SgType *type) {
  return Rose::AST::unspelledType(Rose::AST::referencedType(type));
}

SgPointerType *DirectiveExpressionTypes::decayedPointerType(SgType *type) {
  type = valueType(type);
  if (auto *array = isSgArrayType(type))
    return SageBuilder::buildPointerType(array->get_base_type());
  if (isSgFunctionType(type) != nullptr)
    return SageBuilder::buildPointerType(type);
  return isSgPointerType(type);
}

bool DirectiveExpressionTypes::isDependentValue(SgType *type) {
  return Rose::AST::isDependentType(type) &&
         decayedPointerType(type) == nullptr;
}

SgType *DirectiveExpressionTypes::arithmeticType(SgType *lhs,
                                                 SgType *rhs) const {
  return SageInterface::usualArithmeticConversionType(lhs, rhs, directive_);
}

SgType *DirectiveExpressionTypes::ofUnary(Operator operation,
                                          SgExpression *operand) const {
  SgType *type = requireType(operand, "operand");
  if (isDependentValue(type))
    return SgTypeDependent::createType();
  if (isVector(type))
    return typeOfVectors(operation, type, type);
  const std::optional<BuiltInOperator> kind = builtInOperator(operation);
  if (!kind.has_value()) {
    if (operation != SgFunctionCallExp::e_logical_not || !isCondition(type))
      fail("logical not has a non-scalar operand");
    return truthType();
  }
  type = builtInOperandTypes(*kind, {operand}, directive_).front();
  SgPointerType *pointer = decayedPointerType(type);
  switch (*kind) {
  case BuiltInOperator::step:
    if (!isArithmetic(type) && isSgPointerType(valueType(type)) == nullptr)
      fail("increment or decrement has a non-scalar operand");
    return type;
  case BuiltInOperator::dereference:
    if (pointer == nullptr || !isKnown(pointer->get_base_type()))
      fail("dereference has an operand that is no pointer");
    return pointer->get_base_type();
  case BuiltInOperator::plus:
    if (SageInterface::is_Cxx_language() && pointer != nullptr)
      return pointer;
    break;
  case BuiltInOperator::complement:
    if (!isInteger(type))
      fail("bit complement has a non-integer operand");
    break;
  default:
    break;
  }
  if (!isArithmetic(type))
    fail("sign has a non-arithmetic operand");
  return arithmeticType(operandType(operand, type),
                        SageBuilder::buildIntType());
}

std::string DirectiveExpressionTypes::ofOrdering(SgExpression *lhs,
                                                 SgExpression *rhs) const {
  const SgTypePtrList types =
      builtInOperandTypes(BuiltInOperator::order, {lhs, rhs}, directive_);
  // A NaN has no order.
  const bool is_partial =
      std::any_of(types.begin(), types.end(),
                  [](SgType *type) { return valueType(type)->isFloatType(); });
  return is_partial ? "partial_ordering" : "strong_ordering";
}

SgType *DirectiveExpressionTypes::ofMemberPointer(SgExpression *operand) {
  SgDeclarationStatement *member = nullptr;
  if (auto *variable = isSgVarRefExp(operand))
    member = variable->get_symbol()->get_declaration()->get_declaration();
  else if (auto *function = isSgMemberFunctionRefExp(operand))
    member = function->get_symbol()->get_declaration();
  if (member == nullptr ||
      member->get_declarationModifier().get_storageModifier().isStatic())
    return nullptr;
  auto *owner = isSgClassDefinition(member->get_scope());
  return owner != nullptr
             ? SageBuilder::buildPointerMemberType(
                   operand->get_type(), owner->get_declaration()->get_type())
             : nullptr;
}

SgType *DirectiveExpressionTypes::ofAddress(SgExpression *operand) const {
  SgType *type = requireType(operand, "address operand");
  if (isDependentValue(type))
    return SgTypeDependent::createType();
  // A static member function is an ordinary function.
  if (auto *function = isSgMemberFunctionType(type))
    type = SageBuilder::buildFunctionType(function);
  return SageBuilder::buildAddressOfResultType(type);
}

SgType *DirectiveExpressionTypes::ofBinary(Operator operation,
                                           SgExpression *&lhs,
                                           SgExpression *&rhs) const {
  SgType *lhs_type = requireType(lhs, "left operand");
  SgType *rhs_type = requireType(rhs, "right operand");
  if (operation == SgFunctionCallExp::e_subscript_operator_surface &&
      decayedPointerType(lhs_type) != nullptr && isDependentValue(rhs_type))
    return elementType(lhs_type);
  if (isDependentValue(lhs_type) || isDependentValue(rhs_type))
    return SgTypeDependent::createType();
  if (isVector(lhs_type) || isVector(rhs_type))
    return typeOfVectors(operation, lhs_type, rhs_type);
  const std::optional<BuiltInOperator> kind = builtInOperator(operation);
  if (!kind.has_value()) {
    switch (operation) {
    case SgFunctionCallExp::e_binary_comma:
      return rhs_type;
    case SgFunctionCallExp::e_binary_assign:
      if (isObject(lhs_type))
        fail("assignment calls an operator of a class");
      return lhs_type;
    default:
      if (!isCondition(lhs_type) || !isCondition(rhs_type))
        fail("logical operation has a non-scalar operand");
      return truthType();
    }
  }

  const SgTypePtrList types =
      builtInOperandTypes(*kind, {lhs, rhs}, directive_);
  lhs_type = types.front();
  rhs_type = types.back();
  SgPointerType *lhs_pointer = decayedPointerType(lhs_type);
  SgPointerType *rhs_pointer = decayedPointerType(rhs_type);
  switch (*kind) {
  case BuiltInOperator::add:
    if (rhs_pointer != nullptr && isInteger(lhs_type))
      return rhs_pointer;
    [[fallthrough]];
  case BuiltInOperator::subtract:
    if (lhs_pointer != nullptr && isInteger(rhs_type))
      return lhs_pointer;
    if (*kind == BuiltInOperator::subtract && lhs_pointer != nullptr &&
        rhs_pointer != nullptr)
      return pointerDifferenceType(directive_);
    break;
  case BuiltInOperator::integer:
    if (!isInteger(lhs_type) || !isInteger(rhs_type))
      fail("integer operation has a non-integer operand");
    // The operands of a shift are promoted on their own.
    if (operation == SgFunctionCallExp::e_binary_left_shift ||
        operation == SgFunctionCallExp::e_binary_right_shift)
      return arithmeticType(operandType(lhs, lhs_type),
                            SageBuilder::buildIntType());
    break;
  case BuiltInOperator::order:
  case BuiltInOperator::equality:
    // Scoped enumerations are only compared with their own type.
    if (SageInterface::isEquivalentType(valueType(lhs_type),
                                        valueType(rhs_type)))
      return truthType();
    // A pointer is compared with a pointer or with a null pointer constant.
    if (!isScalar(lhs_type) || !isScalar(rhs_type))
      fail("comparison has incompatible operands");
    if (isArithmetic(lhs_type) && isArithmetic(rhs_type))
      arithmeticType(lhs_type, rhs_type);
    return truthType();
  case BuiltInOperator::subscript:
    if (!isInteger(lhs_type))
      return elementType(lhs_type);
    std::swap(lhs, rhs);
    return elementType(rhs_type);
  case BuiltInOperator::add_assign:
  case BuiltInOperator::multiply_assign:
  case BuiltInOperator::integer_assign:
    if (isObject(lhs_type))
      fail("compound assignment has a non-scalar left operand");
    return lhs_type;
  default:
    break;
  }
  if (!isArithmetic(lhs_type) || !isArithmetic(rhs_type))
    fail("arithmetic operation has a non-arithmetic operand");
  return arithmeticType(operandType(lhs, lhs_type), operandType(rhs, rhs_type));
}

SgType *
DirectiveExpressionTypes::ofConditional(SgExpression *condition,
                                        SgExpression *&true_expression,
                                        SgExpression *&false_expression) const {
  for (SgExpression *operand : {condition, true_expression, false_expression})
    if (isDependentValue(requireType(operand, "operand")))
      return SgTypeDependent::createType();
  if (!isCondition(requireType(condition, "condition")))
    fail("condition is not scalar");
  SgType *true_type =
      Rose::AST::referencedType(requireType(true_expression, "true operand"));
  SgType *false_type =
      Rose::AST::referencedType(requireType(false_expression, "false operand"));
  const bool is_cxx = SageInterface::is_Cxx_language();
  const bool has_object = isSgClassType(valueType(true_type)) != nullptr ||
                          isSgClassType(valueType(false_type)) != nullptr;
  // In C, and as arguments of a built-in operator function, the operands
  // aren't objects any more, and arrays and functions become pointers.
  bool are_values = !is_cxx;
  if (is_cxx && has_object &&
      !SageInterface::differOnlyInQualifiers(valueType(true_type),
                                             valueType(false_type))) {
    const SgTypePtrList types = convertConditionalOperands(
        true_expression, false_expression, directive_);
    if (types.size() > 1)
      fail("conditional has operands that convert to each other");
    if (!types.empty())
      return types.front();
    const SgTypePtrList operand_types =
        builtInOperandTypes(BuiltInOperator::conditional,
                            {true_expression, false_expression}, directive_);
    true_type = valueType(operand_types.front());
    false_type = valueType(operand_types.back());
    are_values = true;
  }
  const bool arithmetic = isArithmetic(true_type) && isArithmetic(false_type);
  if (are_values) {
    for (SgType **type : {&true_type, &false_type})
      if (SgPointerType *pointer = decayedPointerType(*type))
        *type = pointer;
  }
  SgType *value = Rose::AST::unqualifiedValueType(true_type);
  // C++ doesn't promote operands of the same type.
  if ((!arithmetic || is_cxx) &&
      SageInterface::differOnlyInQualifiers(value, false_type)) {
    // Two objects make the one with more qualifiers, if neither lacks any of
    // the other's. A scalar value has none, and an array becomes a pointer.
    const TypeQualifiers qualifiers = TypeQualifiers::of(true_type);
    const TypeQualifiers others = TypeQualifiers::of(false_type);
    const bool is_object =
        !are_values &&
        (isSgClassType(value) != nullptr ||
         (true_expression->isLValue() && false_expression->isLValue() &&
          (qualifiers.includes(others) || others.includes(qualifiers))));
    if (is_object || isSgArrayType(value) == nullptr)
      return SageInterface::addQualifiers(
          value, is_object && (qualifiers.is_const || others.is_const),
          is_object && (qualifiers.is_volatile || others.is_volatile));
  }
  if (arithmetic)
    return arithmeticType(operandType(true_expression, true_type),
                          operandType(false_expression, false_type));
  SgType *pointer = commonPointerType(true_type, false_type, directive_);
  if (pointer == nullptr)
    fail("conditional has operands without a common type");
  return pointer;
}

SgType *DirectiveExpressionTypes::ofSection(SgExpression *base) const {
  return elementType(requireType(base, "array operand"));
}

SgType *DirectiveExpressionTypes::ofMember(SgType *object_type,
                                           SgExpression *member) const {
  SgType *type = requireType(member, "member");
  auto *variable = isSgVarRefExp(member);
  if (variable == nullptr || SageInterface::isReferenceType(type))
    return type;
  const SgStorageModifier &storage = variable->get_symbol()
                                         ->get_declaration()
                                         ->get_declaration()
                                         ->get_declarationModifier()
                                         .get_storageModifier();
  if (storage.isStatic())
    return type;
  object_type = Rose::AST::referencedType(object_type);
  return SageInterface::addQualifiers(
      type, SageInterface::isConstType(object_type) && !storage.isMutable(),
      SageInterface::isVolatileType(object_type));
}

SgType *DirectiveExpressionTypes::ofCall(SgExpression *callee) const {
  SgType *type = requireType(callee, "callee");
  if (isDependentValue(type))
    return SgTypeDependent::createType();
  SgPointerType *pointer = decayedPointerType(type);
  auto *function = pointer != nullptr
                       ? isSgFunctionType(valueType(pointer->get_base_type()))
                       : nullptr;
  if (function == nullptr || !isKnown(function->get_return_type()))
    fail("call of something that is no function");
  return function->get_return_type();
}

SgType *DirectiveExpressionTypes::ofString(size_t length) const {
  if (length >= static_cast<size_t>(std::numeric_limits<int>::max()))
    fail("string is too long");
  SgType *element = SageBuilder::buildCharType();
  if (SageInterface::is_Cxx_language())
    element = SageBuilder::buildConstType(element);
  const int size = static_cast<int>(length + 1);
  SgIntVal *bound = SageBuilder::buildIntVal_nfi(size, std::to_string(size));
  SageBuilder::initializeSemanticExpressionSourceProvenance(bound);
  return SageBuilder::buildArrayType(element, bound);
}
