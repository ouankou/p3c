#include "sage3basic.h"

#include "directiveExpressions.h"
#include "functionTemplates.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sageBuilder.h"

#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

[[noreturn]] void fail(const char *category, const std::string &detail) {
  std::cerr << "REX_OMP_AST_INVARIANT[" << category << "]: " << detail << '\n';
  ROSE_ABORT();
}

template <typename Expression> Expression *atDirective(Expression *expression) {
  SageInterface::setOneSourcePositionForTransformation(expression);
  return expression;
}

bool fits(unsigned long long value, unsigned bits) {
  return bits == 64 || value >> bits == 0;
}

} // namespace

SgExpression *DirectiveExpressions::buildUnary(Operator operation,
                                               SgExpression *operand) const {
  if (SgExpression *call = operators_.build(operation, operand))
    return call;
  SgType *type = types.ofUnary(operation, operand);
  switch (operation) {
  case SgFunctionCallExp::e_prefix_plus:
    return SageBuilder::buildUnaryAddOp(operand, type);
  case SgFunctionCallExp::e_prefix_minus:
    return SageBuilder::buildMinusOp(operand, type);
  case SgFunctionCallExp::e_logical_not:
    return SageBuilder::buildNotOp(operand, type);
  case SgFunctionCallExp::e_bitwise_not:
    return SageBuilder::buildBitComplementOp(operand, type);
  case SgFunctionCallExp::e_dereference:
    return SageBuilder::buildPointerDerefExp(operand, type);
  case SgFunctionCallExp::e_prefix_increment:
    return SageBuilder::buildPlusPlusOp(operand, type, SgUnaryOp::prefix);
  case SgFunctionCallExp::e_prefix_decrement:
    return SageBuilder::buildMinusMinusOp(operand, type, SgUnaryOp::prefix);
  case SgFunctionCallExp::e_postfix_increment:
    return SageBuilder::buildPlusPlusOp(operand, type, SgUnaryOp::postfix);
  case SgFunctionCallExp::e_postfix_decrement:
    return SageBuilder::buildMinusMinusOp(operand, type, SgUnaryOp::postfix);
  default:
    fail("operator", "a unary operator that no clause can contain");
  }
}

SgExpression *DirectiveExpressions::buildAddress(SgExpression *operand,
                                                 bool is_qualified_name) const {
  // A pointer to a member doesn't call anything.
  SgType *type = is_qualified_name
                     ? DirectiveExpressionTypes::ofMemberPointer(operand)
                     : nullptr;
  if (type == nullptr) {
    if (SgExpression *call =
            operators_.build(SgFunctionCallExp::e_address_of, operand))
      return call;
    type = types.ofAddress(operand);
  }
  return SageBuilder::buildAddressOfOp(
      operand, type,
      is_qualified_name ? SgAddressOfOp::e_address_operand_qualified_id
                        : SgAddressOfOp::e_address_operand_object);
}

SgExpression *buildBuiltInOperation(DirectiveOperators::Surface operation,
                                    SgExpression *lhs, SgExpression *rhs,
                                    SgType *type) {
  switch (operation) {
  case SgFunctionCallExp::e_binary_plus:
    return SageBuilder::buildAddOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_minus:
    return SageBuilder::buildSubtractOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_multiply:
    return SageBuilder::buildMultiplyOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_divide:
    return SageBuilder::buildDivideOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_remainder:
    return SageBuilder::buildModOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_and:
    return SageBuilder::buildBitAndOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_xor:
    return SageBuilder::buildBitXorOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_or:
    return SageBuilder::buildBitOrOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_left_shift:
    return SageBuilder::buildLshiftOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_right_shift:
    return SageBuilder::buildRshiftOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_equal:
    return SageBuilder::buildEqualityOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_not_equal:
    return SageBuilder::buildNotEqualOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_less:
    return SageBuilder::buildLessThanOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_less_equal:
    return SageBuilder::buildLessOrEqualOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_greater:
    return SageBuilder::buildGreaterThanOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_greater_equal:
    return SageBuilder::buildGreaterOrEqualOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_spaceship:
    return SageBuilder::buildSpaceshipOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_logical_and:
    return SageBuilder::buildAndOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_logical_or:
    return SageBuilder::buildOrOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_assign:
    return SageBuilder::buildAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_plus_assign:
    return SageBuilder::buildPlusAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_minus_assign:
    return SageBuilder::buildMinusAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_multiply_assign:
    return SageBuilder::buildMultAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_divide_assign:
    return SageBuilder::buildDivAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_remainder_assign:
    return SageBuilder::buildModAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_left_shift_assign:
    return SageBuilder::buildLshiftAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_right_shift_assign:
    return SageBuilder::buildRshiftAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_and_assign:
    return SageBuilder::buildAndAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_xor_assign:
    return SageBuilder::buildXorAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_or_assign:
    return SageBuilder::buildIorAssignOp(lhs, rhs, type);
  case SgFunctionCallExp::e_binary_comma:
    return SageBuilder::buildCommaOpExp(lhs, rhs, type);
  case SgFunctionCallExp::e_subscript_operator_surface:
    return SageBuilder::buildPntrArrRefExp(lhs, rhs, type);
  default:
    fail("operator", "a binary operator that no clause can contain");
  }
}

SgExpression *DirectiveExpressions::buildBinary(Operator operation,
                                                SgExpression *lhs,
                                                SgExpression *rhs) const {
  if (SgExpression *call = operators_.build(operation, lhs, rhs))
    return call;
  SgType *type = types.ofBinary(operation, lhs, rhs);
  if (operation == SgFunctionCallExp::e_binary_spaceship &&
      isSgTypeDependent(type) == nullptr) {
    const std::string name = types.ofOrdering(lhs, rhs);
    type = names.findType({{"std"}, {name}}, true, false);
    if (type == nullptr)
      fail("three-way-comparison", "'<=>' needs the class 'std::" + name + "'");
  }
  return buildBuiltInOperation(operation, lhs, rhs, type);
}

SgExpression *
DirectiveExpressions::buildConditional(SgExpression *condition,
                                       SgExpression *true_expression,
                                       SgExpression *false_expression) const {
  SgType *type =
      types.ofConditional(condition, true_expression, false_expression);
  return SageBuilder::buildConditionalExp(condition, true_expression,
                                          false_expression, type);
}

namespace {

// Whether only an instance of a template tells which of the functions the call
// means
bool isDependentChoice(const DirectiveNames::Functions &functions,
                       const SgExprListExp &arguments) {
  if (functions.size() < 2 &&
      (functions.empty() ||
       !isFunctionTemplate(functions.front()->get_declaration())))
    return false;
  const SgExpressionPtrList &values = arguments.get_expressions();
  return std::any_of(values.begin(), values.end(),
                     [](SgExpression *value) {
                       return Rose::AST::isDependentType(value->get_type());
                     }) ||
         std::any_of(
             functions.begin(), functions.end(),
             [](SgFunctionSymbol *function) {
               const SgTypePtrList &types =
                   isSgFunctionType(function->get_type())->get_arguments();
               return !isFunctionTemplate(function->get_declaration()) &&
                      std::any_of(types.begin(), types.end(),
                                  Rose::AST::isDependentType);
             });
}

} // namespace

SgExpression *
DirectiveExpressions::buildMember(SgExpression *base, const std::string &name,
                                  bool through_pointer,
                                  const SgExprListExp *arguments) const {
  if (through_pointer)
    base = operators_.buildArrowBase(base);
  const auto buildAccess = [base, through_pointer](SgExpression *member,
                                                   SgType *type) {
    return through_pointer
               ? isSgExpression(SageBuilder::buildArrowExp(base, member, type))
               : SageBuilder::buildDotExp(base, member, type);
  };
  const auto buildDependentAccess = [this, &name, &buildAccess] {
    return buildAccess(names.buildDependentName({{name}}, false),
                       SgTypeDependent::createType());
  };
  CallArgument object(base);
  if (through_pointer) {
    SgPointerType *pointer =
        DirectiveExpressionTypes::decayedPointerType(object.type);
    if (pointer != nullptr)
      object = CallArgument(
          SageBuilder::buildReferenceType(pointer->get_base_type()));
    else if (DirectiveExpressionTypes::isDependentValue(object.type))
      return buildDependentAccess();
    else
      fail("member-reference",
           "'" + name + "' uses -> with a non-pointer base");
  }
  SgType *object_type =
      names.objectType(Rose::AST::referencedType(object.type));
  if (object_type != Rose::AST::referencedType(object.type))
    object.type = object_type;
  auto *class_type =
      isSgClassType(DirectiveExpressionTypes::valueType(object_type));
  auto *declaration =
      class_type != nullptr
          ? isSgClassDeclaration(
                class_type->get_declaration()->get_definingDeclaration())
          : nullptr;
  if (names.isDependentMember(object_type, name))
    return buildDependentAccess();
  if (declaration == nullptr)
    fail("member-reference",
         "'" + name + "' belongs to no object of a complete class");
  SgClassDefinition *definition = declaration->get_definition();
  DirectiveNames::Functions functions;
  if (arguments != nullptr)
    functions = names.memberFunctions(definition, name);
  if (arguments != nullptr && isDependentChoice(functions, *arguments))
    return buildDependentAccess();
  SgExpression *member = functions.size() > 1
                             ? buildFunctionReference(operators_.selectFunction(
                                   {functions}, &object, *arguments))
                             : names.buildMember(definition, name);
  return buildAccess(member, types.ofMember(object_type, member));
}

SgExpression *DirectiveExpressions::buildCallee(
    const std::vector<DirectiveNames::Component> &name, bool global,
    const SgExprListExp &arguments) const {
  std::vector<SgType *> argument_types;
  for (SgExpression *argument : arguments.get_expressions())
    argument_types.push_back(argument->get_type());
  if (names.isDependentCall(name, global, argument_types))
    return names.buildDependentName(name, global);
  const DirectiveNames::CalledFunctions called =
      names.calledFunctions(name, global, argument_types);
  const DirectiveNames::Functions &functions = called.functions;
  if (functions.empty())
    return names.buildValue(name, global);
  if (isDependentChoice(functions, arguments)) {
    SgExpression *member = names.buildDependentName(name, global);
    if (global || name.size() > 1 || !names.object())
      return member;
    auto *access = SageBuilder::buildArrowExp(names.buildThis(), member,
                                              SgTypeDependent::createType());
    access->set_emission_role(SgArrowExp::e_implicit_object_access);
    return access;
  }
  SgFunctionSymbol *function = functions.front();
  if (functions.size() > 1) {
    std::optional<CallArgument> object;
    if (const auto found = names.object())
      object.emplace(SageBuilder::buildReferenceType(found->type));
    function = operators_.selectFunction(called, object ? &*object : nullptr,
                                         arguments);
  }
  return buildFunctionReference(function, global || name.size() > 1);
}

SgExpression *DirectiveExpressions::buildCall(SgExpression *callee,
                                              SgExprListExp *arguments) const {
  SgType *type = callee->get_type();
  if (isSgClassType(DirectiveExpressionTypes::valueType(type)) != nullptr &&
      !DirectiveExpressionTypes::isDependentValue(type))
    return operators_.buildCall(callee, arguments);
  auto *call = SageBuilder::buildFunctionCallExp(callee, types.ofCall(callee),
                                                 arguments);
  // The declared type of a template has the names of its parameters.
  SgFunctionDeclaration *function = call->getAssociatedFunctionDeclaration();
  if (function != nullptr && isFunctionTemplate(function) &&
      Rose::AST::isDependentType(call->get_type())) {
    CallArguments values;
    for (SgExpression *argument : arguments->get_expressions())
      values.emplace_back(argument);
    const std::optional<CallSignature> signature =
        signatureForArguments(function, values, names, nullptr);
    if (signature)
      call->set_expression_type(signature->result);
  }
  return call;
}

// The type of an integer literal is the first one that can represent it.
SgExpression *
DirectiveExpressions::buildInteger(const Integer &integer,
                                   const std::string &spelling) const {
  const unsigned long long value = integer.value;
  const unsigned long_bits =
      SageInterface::getProject(directive_)->get_mode_32_bit() ? 32 : 64;
  const auto represents = [&](unsigned longs, unsigned bits, bool is_unsigned) {
    return longs >= integer.longs &&
           (is_unsigned ? integer.has_unsigned_suffix || !integer.is_decimal
                        : !integer.has_unsigned_suffix) &&
           fits(value, is_unsigned ? bits : bits - 1);
  };
  SgValueExp *literal = nullptr;
  if (represents(0, 32, false))
    literal = SageBuilder::buildIntVal_nfi(static_cast<int>(value), spelling);
  else if (represents(0, 32, true))
    literal = SageBuilder::buildUnsignedIntVal_nfi(
        static_cast<unsigned int>(value), spelling);
  else if (represents(1, long_bits, false))
    literal =
        SageBuilder::buildLongIntVal_nfi(static_cast<long>(value), spelling);
  else if (represents(1, long_bits, true))
    literal = SageBuilder::buildUnsignedLongVal_nfi(
        static_cast<unsigned long>(value), spelling);
  else if (represents(2, 64, false))
    literal = SageBuilder::buildLongLongIntVal_nfi(
        static_cast<long long>(value), spelling);
  else if (represents(2, 64, true))
    literal = SageBuilder::buildUnsignedLongLongIntVal_nfi(value, spelling);
  else
    fail("integer-literal", "no type can represent '" + spelling + "'");
  literal->set_literal_spelling_form(SgValueExp::e_literal_source_spelled);
  return atDirective(literal);
}

SgExpression *DirectiveExpressions::buildSection(SgExpression *base,
                                                 SgExpression *lower,
                                                 SgExpression *length,
                                                 SgExpression *stride) const {
  const auto bound = [](SgExpression *expression) -> SgExpression * {
    if (expression != nullptr)
      return expression;
    return atDirective(SageBuilder::buildNullExpression_nfi(
        SgNullExpression::e_null_expression_syntactic_absence));
  };
  SgExpression *subscript =
      atDirective(SageBuilder::buildSubscriptExpression_nfi(
          bound(lower), bound(length), bound(stride)));
  return SageBuilder::buildPntrArrRefExp(base, subscript,
                                         types.ofSection(base));
}
