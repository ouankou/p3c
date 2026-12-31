#include "builtInOperators.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <algorithm>

namespace {

SgType *valueType(SgType *type) {
  return Rose::AST::unspelledType(Rose::AST::referencedType(type));
}

bool isScopedEnum(SgType *type) {
  auto *named = isSgEnumType(type);
  return named != nullptr &&
         isSgEnumDeclaration(named->get_declaration())->get_isScopedEnum();
}

bool isInteger(SgType *type) {
  return type->isIntegerType() ||
         (isSgEnumType(type) != nullptr && !isScopedEnum(type));
}

bool isArithmetic(SgType *type) {
  return isInteger(type) || type->isFloatType();
}

bool isMemberPointer(SgType *type) {
  return isSgPointerMemberType(type) != nullptr;
}

bool isObjectPointer(SgType *type) {
  return isSgPointerType(type) != nullptr && !isMemberPointer(type);
}

bool changesOperand(BuiltInOperator operation) {
  switch (operation) {
  case BuiltInOperator::step:
  case BuiltInOperator::add_assign:
  case BuiltInOperator::multiply_assign:
  case BuiltInOperator::integer_assign:
    return true;
  default:
    return false;
  }
}

// The types of the parameters for an operand: its own type, or those that its
// class converts to. An operand that is changed has to be an object, so its
// parameter is a reference.
SgTypePtrList parameterTypes(const CallArgument &operand, bool is_changed) {
  SgTypePtrList types;
  for (SgType *type : convertedTypes(operand)) {
    if (!is_changed) {
      type = valueType(type);
      if (auto *array = isSgArrayType(type))
        type = SageBuilder::buildPointerType(array->get_base_type());
      else if (isSgFunctionType(type) != nullptr)
        type = SageBuilder::buildPointerType(type);
    } else if (isSgReferenceType(Rose::AST::unspelledType(type)) == nullptr ||
               SageInterface::isConstType(Rose::AST::referencedType(type))) {
      continue;
    } else {
      type = Rose::AST::unspelledType(type);
    }
    types.push_back(type);
  }
  return types;
}

class FunctionSet {
public:
  FunctionSet(const CallArguments &operands, SgNode *target)
      : operands_(operands), target_(target) {}

  // Adds the function if it takes the operands.
  void add(const SgTypePtrList &parameters) {
    BuiltInFunction function{parameters, {}};
    for (size_t index = 0; index < parameters.size(); ++index) {
      function.conversions.push_back(ArgumentConversion::toParameter(
          parameters[index], operands_[index], target_));
      if (!function.conversions.back().isPossible() ||
          !function.conversions.back().isCertain())
        return;
    }
    const bool is_new =
        std::none_of(functions.begin(), functions.end(),
                     [&parameters](const BuiltInFunction &other) {
                       return std::equal(parameters.begin(), parameters.end(),
                                         other.parameters.begin(),
                                         SageInterface::isEquivalentType);
                     });
    if (is_new)
      functions.push_back(function);
  }

  SgType *promoted(SgType *type) const {
    return SageInterface::usualArithmeticConversionType(
        type, SageBuilder::buildIntType(), target_);
  }

  std::vector<BuiltInFunction> functions;

private:
  const CallArguments &operands_;
  SgNode *const target_;
};

void addUnaryFunctions(BuiltInOperator operation, SgType *type,
                       FunctionSet &set) {
  SgType *value = valueType(type);
  switch (operation) {
  case BuiltInOperator::step:
    if (isObjectPointer(value) ||
        (isArithmetic(value) && isSgEnumType(value) == nullptr))
      set.add({type});
    return;
  case BuiltInOperator::dereference:
    if (isObjectPointer(value))
      set.add({type});
    return;
  case BuiltInOperator::plus:
    if (isObjectPointer(value))
      set.add({type});
    [[fallthrough]];
  case BuiltInOperator::minus:
    if (isArithmetic(value))
      set.add({set.promoted(value)});
    return;
  case BuiltInOperator::complement:
    if (isInteger(value))
      set.add({set.promoted(value)});
    return;
  default:
    ROSE_ABORT();
  }
}

// Whether the operator takes two operands of the type, which isn't an
// arithmetic one
bool takesTwo(BuiltInOperator operation, SgType *type) {
  switch (operation) {
  case BuiltInOperator::subtract:
    return isObjectPointer(type);
  case BuiltInOperator::order:
    return isObjectPointer(type) || isSgEnumType(type) != nullptr;
  case BuiltInOperator::equality:
    return isSgPointerType(type) != nullptr || isSgEnumType(type) != nullptr ||
           isSgTypeNullptr(type) != nullptr;
  case BuiltInOperator::conditional:
    return isSgPointerType(type) != nullptr || isScopedEnum(type);
  default:
    return false;
  }
}

bool takesArithmetic(BuiltInOperator operation, SgType *left, SgType *right) {
  switch (operation) {
  case BuiltInOperator::integer:
  case BuiltInOperator::integer_assign:
    return isInteger(left) && isInteger(right);
  case BuiltInOperator::subscript:
    return false;
  default:
    return isArithmetic(left) && isArithmetic(right);
  }
}

void addBinaryFunctions(BuiltInOperator operation, SgType *left, SgType *right,
                        FunctionSet &set, SgNode *target) {
  SgType *left_value = valueType(left);
  if (takesArithmetic(operation, left_value, right))
    set.add({changesOperand(operation) ? left : set.promoted(left_value),
             set.promoted(right)});
  SgType *offset = pointerDifferenceType(target);
  const bool takes_offset = operation == BuiltInOperator::add ||
                            operation == BuiltInOperator::subtract ||
                            operation == BuiltInOperator::subscript ||
                            operation == BuiltInOperator::add_assign;
  if (takes_offset && isObjectPointer(left_value) && isInteger(right))
    set.add({left, offset});
  if ((operation == BuiltInOperator::add ||
       operation == BuiltInOperator::subscript) &&
      isInteger(left_value) && isObjectPointer(right))
    set.add({offset, right});
  // Two pointers can also have a common type that neither of them has.
  SgType *common = isSgPointerType(left_value) != nullptr
                       ? compositePointerType(left_value, right, target)
                       : nullptr;
  for (SgType *type : {left, right, common})
    if (type != nullptr && takesTwo(operation, type))
      set.add({type, type});
}

} // namespace

SgType *pointerDifferenceType(SgNode *target) {
  SgType *size_type = valueType(SageInterface::requireTargetSizeType(target));
  if (isSgTypeUnsignedInt(size_type) != nullptr)
    return SageBuilder::buildIntType();
  if (isSgTypeUnsignedLong(size_type) != nullptr)
    return SageBuilder::buildLongType();
  ROSE_ASSERT(isSgTypeUnsignedLongLong(size_type) != nullptr);
  return SageBuilder::buildLongLongType();
}

std::optional<BuiltInOperator>
builtInOperator(SgFunctionCallExp::source_operator_surface_enum surface) {
  switch (surface) {
  case SgFunctionCallExp::e_prefix_plus:
    return BuiltInOperator::plus;
  case SgFunctionCallExp::e_prefix_minus:
    return BuiltInOperator::minus;
  case SgFunctionCallExp::e_bitwise_not:
    return BuiltInOperator::complement;
  case SgFunctionCallExp::e_dereference:
    return BuiltInOperator::dereference;
  case SgFunctionCallExp::e_prefix_increment:
  case SgFunctionCallExp::e_postfix_increment:
  case SgFunctionCallExp::e_prefix_decrement:
  case SgFunctionCallExp::e_postfix_decrement:
    return BuiltInOperator::step;
  case SgFunctionCallExp::e_binary_plus:
    return BuiltInOperator::add;
  case SgFunctionCallExp::e_binary_minus:
    return BuiltInOperator::subtract;
  case SgFunctionCallExp::e_binary_multiply:
  case SgFunctionCallExp::e_binary_divide:
    return BuiltInOperator::multiply_or_divide;
  case SgFunctionCallExp::e_binary_remainder:
  case SgFunctionCallExp::e_binary_and:
  case SgFunctionCallExp::e_binary_or:
  case SgFunctionCallExp::e_binary_xor:
  case SgFunctionCallExp::e_binary_left_shift:
  case SgFunctionCallExp::e_binary_right_shift:
    return BuiltInOperator::integer;
  case SgFunctionCallExp::e_binary_less:
  case SgFunctionCallExp::e_binary_less_equal:
  case SgFunctionCallExp::e_binary_greater:
  case SgFunctionCallExp::e_binary_greater_equal:
  case SgFunctionCallExp::e_binary_spaceship:
    return BuiltInOperator::order;
  case SgFunctionCallExp::e_binary_equal:
  case SgFunctionCallExp::e_binary_not_equal:
    return BuiltInOperator::equality;
  case SgFunctionCallExp::e_subscript_operator_surface:
    return BuiltInOperator::subscript;
  case SgFunctionCallExp::e_binary_plus_assign:
  case SgFunctionCallExp::e_binary_minus_assign:
    return BuiltInOperator::add_assign;
  case SgFunctionCallExp::e_binary_multiply_assign:
  case SgFunctionCallExp::e_binary_divide_assign:
    return BuiltInOperator::multiply_assign;
  case SgFunctionCallExp::e_binary_remainder_assign:
  case SgFunctionCallExp::e_binary_and_assign:
  case SgFunctionCallExp::e_binary_or_assign:
  case SgFunctionCallExp::e_binary_xor_assign:
  case SgFunctionCallExp::e_binary_left_shift_assign:
  case SgFunctionCallExp::e_binary_right_shift_assign:
    return BuiltInOperator::integer_assign;
  default:
    return std::nullopt;
  }
}

std::vector<BuiltInFunction> builtInFunctions(BuiltInOperator operation,
                                              const CallArguments &operands,
                                              SgNode *target) {
  FunctionSet set(operands, target);
  for (SgType *left :
       parameterTypes(operands.front(), changesOperand(operation))) {
    if (operands.size() == 1) {
      addUnaryFunctions(operation, left, set);
      continue;
    }
    for (SgType *right : parameterTypes(operands.back(), false))
      addBinaryFunctions(operation, left, right, set, target);
  }
  return set.functions;
}

SgTypePtrList builtInOperandTypes(BuiltInOperator operation,
                                  const SgExpressionPtrList &operands,
                                  SgNode *target) {
  SgTypePtrList types;
  for (SgExpression *operand : operands)
    types.push_back(operand->get_type());
  if (std::none_of(types.begin(), types.end(), [](SgType *type) {
        return isSgClassType(valueType(type)) != nullptr;
      }))
    return types;
  const std::vector<BuiltInFunction> functions = builtInFunctions(
      operation, CallArguments(operands.begin(), operands.end()), target);
  const auto best = bestFunction(functions);
  if (best == functions.end())
    return types;
  for (size_t index = 0; index < types.size(); ++index)
    if (SgFunctionDeclaration *conversion =
            best->conversions[index].conversionFunction()) {
      SgType *converted = conversion->get_type()->get_return_type();
      types[index] = changesOperand(operation) && index == 0
                         ? Rose::AST::referencedType(converted)
                         : valueType(converted);
    }
  return types;
}
