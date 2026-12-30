#include "directiveOperators.h"

#include "argumentConversions.h"
#include "builtInOperators.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using Surface = DirectiveOperators::Surface;

[[noreturn]] void fail(const std::string &message) {
  std::cerr << "REX_OMP_AST_INVARIANT[operator-call]: " << message << '\n';
  ROSE_ABORT();
}

const char *functionName(Surface surface) {
  switch (surface) {
  case SgFunctionCallExp::e_prefix_plus:
  case SgFunctionCallExp::e_binary_plus:
    return "operator+";
  case SgFunctionCallExp::e_prefix_minus:
  case SgFunctionCallExp::e_binary_minus:
    return "operator-";
  case SgFunctionCallExp::e_dereference:
  case SgFunctionCallExp::e_binary_multiply:
    return "operator*";
  case SgFunctionCallExp::e_address_of:
  case SgFunctionCallExp::e_binary_and:
    return "operator&";
  case SgFunctionCallExp::e_logical_not:
    return "operator!";
  case SgFunctionCallExp::e_bitwise_not:
    return "operator~";
  case SgFunctionCallExp::e_prefix_increment:
  case SgFunctionCallExp::e_postfix_increment:
    return "operator++";
  case SgFunctionCallExp::e_prefix_decrement:
  case SgFunctionCallExp::e_postfix_decrement:
    return "operator--";
  case SgFunctionCallExp::e_binary_divide:
    return "operator/";
  case SgFunctionCallExp::e_binary_remainder:
    return "operator%";
  case SgFunctionCallExp::e_binary_xor:
    return "operator^";
  case SgFunctionCallExp::e_binary_or:
    return "operator|";
  case SgFunctionCallExp::e_binary_assign:
    return "operator=";
  case SgFunctionCallExp::e_binary_less:
    return "operator<";
  case SgFunctionCallExp::e_binary_greater:
    return "operator>";
  case SgFunctionCallExp::e_binary_plus_assign:
    return "operator+=";
  case SgFunctionCallExp::e_binary_minus_assign:
    return "operator-=";
  case SgFunctionCallExp::e_binary_multiply_assign:
    return "operator*=";
  case SgFunctionCallExp::e_binary_divide_assign:
    return "operator/=";
  case SgFunctionCallExp::e_binary_remainder_assign:
    return "operator%=";
  case SgFunctionCallExp::e_binary_xor_assign:
    return "operator^=";
  case SgFunctionCallExp::e_binary_and_assign:
    return "operator&=";
  case SgFunctionCallExp::e_binary_or_assign:
    return "operator|=";
  case SgFunctionCallExp::e_binary_left_shift:
    return "operator<<";
  case SgFunctionCallExp::e_binary_right_shift:
    return "operator>>";
  case SgFunctionCallExp::e_binary_left_shift_assign:
    return "operator<<=";
  case SgFunctionCallExp::e_binary_right_shift_assign:
    return "operator>>=";
  case SgFunctionCallExp::e_binary_equal:
    return "operator==";
  case SgFunctionCallExp::e_binary_not_equal:
    return "operator!=";
  case SgFunctionCallExp::e_binary_less_equal:
    return "operator<=";
  case SgFunctionCallExp::e_binary_greater_equal:
    return "operator>=";
  case SgFunctionCallExp::e_binary_spaceship:
    return "operator<=>";
  case SgFunctionCallExp::e_binary_logical_and:
    return "operator&&";
  case SgFunctionCallExp::e_binary_logical_or:
    return "operator||";
  case SgFunctionCallExp::e_call_operator_surface:
    return "operator()";
  case SgFunctionCallExp::e_subscript_operator_surface:
    return "operator[]";
  case SgFunctionCallExp::e_arrow_operator_surface:
    return "operator->";
  default:
    fail("an operator that no clause can contain");
  }
}

// The type of the value that an expression of the type refers to
SgType *valueType(SgType *type) {
  return Rose::AST::unspelledType(Rose::AST::referencedType(type));
}

// How C++20 uses a function for an operator of another name: "x != y" is
// "!(x == y)" or "!(y == x)", and "x < y" is "(x <=> y) < 0" or
// "0 < (y <=> x)". The former is better if both are equally good.
enum class Rewriting { none, same_order, swapped };

struct Candidate {
  // Null for a built-in operator. A conversion function stands for the call of
  // the function that it returns.
  SgFunctionSymbol *function;
  bool is_member;
  // One for each operand, also if the function takes them in another order
  ArgumentConversions conversions;
  Rewriting rewriting = Rewriting::none;
};

// The object of a member function counts as a parameter, too.
SgTypePtrList parameterTypes(SgFunctionSymbol *function) {
  SgTypePtrList types = isSgFunctionType(function->get_type())->get_arguments();
  if (auto *member = isSgMemberFunctionType(function->get_type())) {
    SgType *object = SageInterface::addQualifiers(member->get_class_type(),
                                                  member->isConstFunc(),
                                                  member->isVolatileFunc());
    if (member->isRvalueReferenceFunc())
      types.insert(types.begin(),
                   SageBuilder::buildRvalueReferenceType(object));
    else
      types.insert(types.begin(), SageBuilder::buildReferenceType(object));
  }
  return types;
}

bool haveSameParameterTypes(const Candidate &first, const Candidate &second) {
  if (first.function == nullptr || second.function == nullptr)
    return false;
  const SgTypePtrList types = parameterTypes(first.function);
  const SgTypePtrList others = parameterTypes(second.function);
  return std::equal(types.begin(), types.end(), others.begin(), others.end(),
                    SageInterface::isEquivalentType);
}

bool isBetter(const Candidate &first, const Candidate &second) {
  const bool is_better = isOneBetter(first.conversions, second.conversions);
  const bool is_worse = isOneBetter(second.conversions, first.conversions);
  if (is_better != is_worse)
    return is_better;
  // The same parameters can take the operands in both orders. C++ calls this
  // ambiguous if each order is better for one operand, but the compilers don't.
  if (is_better && !haveSameParameterTypes(first, second))
    return false;
  return first.rewriting < second.rewriting;
}

bool isPostfix(Surface surface) {
  return surface == SgFunctionCallExp::e_postfix_increment ||
         surface == SgFunctionCallExp::e_postfix_decrement;
}

bool areAllPossible(const ArgumentConversions &conversions) {
  return std::all_of(conversions.begin(), conversions.end(),
                     [](const ArgumentConversion &conversion) {
                       return conversion.isPossible();
                     });
}

// Empty if the function doesn't take the operands
ArgumentConversions
conversionsTo(const DirectiveNames::OperatorFunction &function, Surface surface,
              const CallArguments &operands, SgNode *directive) {
  ArgumentConversions conversions;
  auto *type = isSgFunctionType(function.symbol->get_type());
  ROSE_ASSERT(type != nullptr);
  if (function.definition != nullptr)
    conversions.push_back(ArgumentConversion::toObject(
        type, function.definition, operands.front()));
  const size_t first = conversions.size();
  const SgTypePtrList &types = type->get_arguments();
  const SgInitializedNamePtrList &parameters =
      function.symbol->get_declaration()->get_args();
  ROSE_ASSERT(types.size() == parameters.size());
  const bool has_ellipsis =
      !types.empty() && isSgTypeEllipse(types.back()) != nullptr;
  const size_t named = types.size() - (has_ellipsis ? 1 : 0);
  const size_t arguments = operands.size() - first;
  // A postfix operator has an unused parameter.
  const size_t required = arguments + (isPostfix(surface) ? 1 : 0);
  if (required > named && !has_ellipsis)
    return {};
  for (size_t index = required; index < named; ++index)
    if (parameters[index]->get_initializer() == nullptr)
      return {};
  for (size_t index = 0; index < arguments; ++index)
    conversions.push_back(
        index < named ? ArgumentConversion::toParameter(
                            types[index], operands[first + index], directive)
                      : ArgumentConversion::toEllipsis());
  return areAllPossible(conversions) ? conversions : ArgumentConversions();
}

// For operands that are no objects of classes, a function counts only if it has
// a parameter with the enumeration of its operand.
bool takesEnumeration(SgFunctionSymbol *function,
                      const std::vector<SgType *> &operands) {
  const SgTypePtrList &types =
      isSgFunctionType(function->get_type())->get_arguments();
  for (size_t index = 0; index < operands.size() && index < types.size();
       ++index)
    if (isSgEnumType(operands[index]) != nullptr &&
        SageInterface::isEquivalentType(valueType(types[index]),
                                        operands[index]))
      return true;
  return false;
}

bool isTemplate(SgFunctionSymbol *function) {
  return isSgTemplateFunctionSymbol(function) != nullptr ||
         isSgTemplateMemberFunctionSymbol(function) != nullptr;
}

bool isComparison(Surface surface) {
  switch (surface) {
  case SgFunctionCallExp::e_binary_equal:
  case SgFunctionCallExp::e_binary_not_equal:
  case SgFunctionCallExp::e_binary_less:
  case SgFunctionCallExp::e_binary_less_equal:
  case SgFunctionCallExp::e_binary_greater:
  case SgFunctionCallExp::e_binary_greater_equal:
    return true;
  default:
    return false;
  }
}

// The built-in operator can be better than those of the program.
void addBuiltInOperator(Surface surface, const CallArguments &operands,
                        SgNode *directive, std::vector<Candidate> &candidates) {
  const std::optional<BuiltInOperator> operation = builtInOperator(surface);
  if (!operation.has_value())
    return;
  const size_t count = candidates.size();
  for (const BuiltInFunction &function :
       builtInFunctions(*operation, operands, directive)) {
    // A function of the program replaces one with the same parameters.
    const bool is_replaced = std::any_of(
        candidates.begin(), candidates.begin() + count,
        [&function](const Candidate &candidate) {
          const SgTypePtrList &types =
              isSgFunctionType(candidate.function->get_type())->get_arguments();
          return !candidate.is_member &&
                 std::equal(types.begin(), types.end(),
                            function.parameters.begin(),
                            function.parameters.end(),
                            SageInterface::isEquivalentType);
        });
    if (!is_replaced)
      candidates.push_back({nullptr, false, function.conversions});
  }
}

// The type of the function if the type is a pointer or a reference to one
SgFunctionType *calledType(SgType *type) {
  type = valueType(type);
  if (auto *pointer = isSgPointerType(type))
    if (isSgPointerMemberType(type) == nullptr)
      type = valueType(pointer->get_base_type());
  return isSgMemberFunctionType(type) == nullptr ? isSgFunctionType(type)
                                                 : nullptr;
}

// An object can be called if its class converts to a function.
void addConvertedFunctions(const CallArguments &operands, SgNode *directive,
                           std::vector<Candidate> &candidates) {
  const CallArgument &object = operands.front();
  for (SgMemberFunctionDeclaration *conversion :
       usableConversionFunctions(object)) {
    SgType *result = conversion->get_type()->get_return_type();
    SgFunctionType *function = calledType(result);
    if (function == nullptr)
      continue;
    const SgTypePtrList &types = function->get_arguments();
    const bool has_ellipsis =
        !types.empty() && isSgTypeEllipse(types.back()) != nullptr;
    const size_t named = types.size() - (has_ellipsis ? 1 : 0);
    const size_t arguments = operands.size() - 1;
    if (arguments < named || (arguments > named && !has_ellipsis))
      continue;
    ArgumentConversions conversions = {
        ArgumentConversion::toParameter(result, object, directive)};
    for (size_t index = 0; index < arguments; ++index)
      conversions.push_back(
          index < named ? ArgumentConversion::toParameter(
                              types[index], operands[index + 1], directive)
                        : ArgumentConversion::toEllipsis());
    if (areAllPossible(conversions))
      candidates.push_back(
          {isSgFunctionSymbol(
               conversion->search_for_symbol_from_symbol_table()),
           true, std::move(conversions)});
  }
}

// The object is null if the function isn't a member of a class.
SgExpression *buildCallOf(SgFunctionSymbol *function, Surface surface,
                          SgExpression *object, SgExprListExp *arguments) {
  SgExpression *callee = nullptr;
  if (object != nullptr) {
    SgExpression *member = SageBuilder::buildMemberFunctionRefExp(
        isSgMemberFunctionSymbol(function), false, false);
    callee = SageBuilder::buildDotExp(object, member, member->get_type());
  } else {
    callee = SageBuilder::buildFunctionRefExp(function);
  }
  SgUnsignedCharList roles(arguments->get_expressions().size(),
                           SgFunctionCallExp::e_source_operator_operand);
  if (isPostfix(surface)) {
    arguments->append_expression(SageBuilder::buildIntVal(0));
    roles.push_back(SgFunctionCallExp::e_semantic_operator_operand);
  }
  SgFunctionCallExp *call = SageBuilder::buildFunctionCallExp(
      callee, isSgFunctionType(function->get_type())->get_return_type(),
      arguments);
  call->set_uses_operator_syntax(true);
  call->set_source_operator_surface(surface);
  call->set_source_operator_callee_form(
      object != nullptr ? SgFunctionCallExp::e_member_operator_callee
                        : SgFunctionCallExp::e_nonmember_operator_callee);
  call->set_source_operator_operand_roles(roles);
  return call;
}

// Adds the functions with the name of the operator that take the operands.
// Returns whether a template can give the result another type.
bool addFunctions(Surface surface, const CallArguments &operands,
                  Rewriting rewriting, const DirectiveNames &names,
                  std::vector<Candidate> &candidates) {
  std::vector<SgType *> types;
  for (const CallArgument &operand : operands)
    types.push_back(valueType(operand.type));
  const bool has_object =
      std::any_of(types.begin(), types.end(),
                  [](SgType *type) { return isSgClassType(type) != nullptr; });
  bool has_template = false;
  for (const DirectiveNames::OperatorFunction &candidate :
       names.operatorFunctions(functionName(surface), types)) {
    SgFunctionSymbol *function = candidate.symbol;
    // The assignment of a class hides those of its base classes.
    if (surface == SgFunctionCallExp::e_binary_assign &&
        (candidate.definition == nullptr ||
         !SageInterface::isEquivalentType(
             candidate.definition->get_declaration()->get_type(),
             types.front())))
      continue;
    if (isTemplate(function)) {
      // A comparison has the type bool then, like the built-in one.
      if (!isComparison(surface) ||
          isSgTypeBool(valueType(
              function->get_declaration()->get_type()->get_return_type())) ==
              nullptr)
        has_template = true;
      continue;
    }
    if (!has_object && !takesEnumeration(function, types))
      continue;
    if (rewriting != Rewriting::none &&
        surface == SgFunctionCallExp::e_binary_equal &&
        !names.isRewriteTarget(candidate, types.front()))
      continue;
    ArgumentConversions conversions =
        conversionsTo(candidate, surface, operands, names.directive());
    if (conversions.empty())
      continue;
    if (rewriting == Rewriting::swapped)
      std::reverse(conversions.begin(), conversions.end());
    candidates.push_back({function, candidate.definition != nullptr,
                          std::move(conversions), rewriting});
  }
  return has_template;
}

// Adds the functions "operator==" and "operator<=>" that C++20 uses for the
// comparison.
void addRewrittenFunctions(Surface comparison, const CallArguments &operands,
                           const DirectiveNames &names,
                           std::vector<Candidate> &candidates) {
  const Surface surface =
      comparison == SgFunctionCallExp::e_binary_equal ||
              comparison == SgFunctionCallExp::e_binary_not_equal
          ? SgFunctionCallExp::e_binary_equal
          : SgFunctionCallExp::e_binary_spaceship;
  if (surface != comparison)
    addFunctions(surface, operands, Rewriting::same_order, names, candidates);
  addFunctions(surface, {operands.back(), operands.front()}, Rewriting::swapped,
               names, candidates);
}

// The best function for the operands. It is null if the operator has its
// built-in meaning.
Candidate findFunction(Surface surface, const CallArguments &operands,
                       const DirectiveNames &names, bool can_rewrite) {
  const std::string name = functionName(surface);
  std::vector<Candidate> candidates;
  const bool has_template =
      addFunctions(surface, operands, Rewriting::none, names, candidates);
  if (can_rewrite)
    addRewrittenFunctions(surface, operands, names, candidates);
  if (surface == SgFunctionCallExp::e_call_operator_surface)
    addConvertedFunctions(operands, names.directive(), candidates);
  if (candidates.empty()) {
    if (has_template)
      fail("'" + name + "' is a function template");
    return {nullptr, false, {}};
  }
  addBuiltInOperator(surface, operands, names.directive(), candidates);
  const auto best = bestFunction(candidates, isBetter);
  if (best != candidates.end())
    return *best;
  fail("the call of '" + name + "' is ambiguous");
}

// Whether the type is "std::strong_ordering" or one of the other two classes of
// <compare>. The standard says what their comparisons with 0 mean, but not
// which functions the library has for them.
bool isComparisonCategory(SgType *type) {
  auto *class_type = isSgClassType(valueType(type));
  if (class_type == nullptr)
    return false;
  SgDeclarationStatement *declaration = class_type->get_declaration();
  const std::string name = class_type->get_name().getString();
  if (name != "strong_ordering" && name != "weak_ordering" &&
      name != "partial_ordering")
    return false;
  auto *scope = isSgNamespaceDefinitionStatement(declaration->get_scope());
  while (scope != nullptr &&
         scope->get_namespaceDeclaration()->get_isInlinedNamespace())
    scope = isSgNamespaceDefinitionStatement(
        scope->get_namespaceDeclaration()->get_scope());
  return scope != nullptr &&
         scope->get_namespaceDeclaration()->get_name() == "std" &&
         isSgGlobal(scope->get_namespaceDeclaration()->get_scope()) != nullptr;
}

// The type of a comparison through a function for another operator
SgType *typeOfRewritten(Surface surface, const Candidate &candidate,
                        const DirectiveNames &names) {
  SgType *result =
      candidate.function->get_declaration()->get_type()->get_return_type();
  SgType *truth = SageBuilder::buildBoolType();
  if (surface == SgFunctionCallExp::e_binary_equal ||
      surface == SgFunctionCallExp::e_binary_not_equal) {
    if (isSgTypeBool(valueType(result)) == nullptr)
      fail("only an 'operator==' of type bool stands for other comparisons");
    return truth;
  }
  if (isComparisonCategory(result))
    return truth;
  // "(x <=> y) < 0" or "0 < (y <=> x)"
  CallArguments operands = {CallArgument(result), CallArgument::zero()};
  if (candidate.rewriting == Rewriting::swapped)
    std::swap(operands.front(), operands.back());
  if (SgFunctionSymbol *function =
          findFunction(surface, operands, names, false).function)
    return function->get_declaration()->get_type()->get_return_type();
  if (builtInFunctions(BuiltInOperator::order, operands, names.directive())
          .empty())
    fail("the result of 'operator<=>' cannot be compared with 0");
  return truth;
}

// As in ordinary code, Sage has no node for the call of the function.
SgExpression *buildRewritten(Surface surface, const Candidate &candidate,
                             SgExpression *left, SgExpression *right,
                             const DirectiveNames &names) {
  SgType *type = typeOfRewritten(surface, candidate, names);
  switch (surface) {
  case SgFunctionCallExp::e_binary_equal:
    return SageBuilder::buildEqualityOp(left, right, type);
  case SgFunctionCallExp::e_binary_not_equal:
    return SageBuilder::buildNotEqualOp(left, right, type);
  case SgFunctionCallExp::e_binary_less:
    return SageBuilder::buildLessThanOp(left, right, type);
  case SgFunctionCallExp::e_binary_less_equal:
    return SageBuilder::buildLessOrEqualOp(left, right, type);
  case SgFunctionCallExp::e_binary_greater:
    return SageBuilder::buildGreaterThanOp(left, right, type);
  case SgFunctionCallExp::e_binary_greater_equal:
    return SageBuilder::buildGreaterOrEqualOp(left, right, type);
  default:
    fail("an operator that is no comparison");
  }
}

} // namespace

SgExpression *DirectiveOperators::build(Surface surface, SgExpression *left,
                                        SgExpression *right) const {
  if (!SageInterface::is_Cxx_language())
    return nullptr;
  CallArguments operands = {CallArgument(left)};
  if (right != nullptr)
    operands.emplace_back(right);
  const bool has_class = std::any_of(
      operands.begin(), operands.end(), [](const CallArgument &operand) {
        SgType *type = valueType(operand.type);
        return isSgClassType(type) != nullptr || isSgEnumType(type) != nullptr;
      });
  if (!has_class)
    return nullptr;
  const bool can_rewrite =
      isComparison(surface) && !isBeforeCxx20(names_.directive());
  const Candidate best = findFunction(surface, operands, names_, can_rewrite);
  SgFunctionSymbol *function = best.function;
  if (function == nullptr)
    return nullptr;
  if (best.rewriting != Rewriting::none)
    return buildRewritten(surface, best, left, right, names_);
  const bool is_member = isSgMemberFunctionSymbol(function) != nullptr;
  SgExprListExp *arguments = SageBuilder::buildExprListExp();
  if (!is_member)
    arguments->append_expression(left);
  if (right != nullptr)
    arguments->append_expression(right);
  return buildCallOf(function, surface, is_member ? left : nullptr, arguments);
}

SgExpression *DirectiveOperators::buildCall(SgExpression *object,
                                            SgExprListExp *arguments) const {
  CallArguments operands = {CallArgument(object)};
  for (SgExpression *argument : arguments->get_expressions())
    operands.emplace_back(argument);
  const auto surface = SgFunctionCallExp::e_call_operator_surface;
  SgFunctionSymbol *function =
      findFunction(surface, operands, names_, false).function;
  if (function == nullptr)
    fail("the object has no 'operator()' for the arguments");
  if (function->get_declaration()
          ->get_specialFunctionModifier()
          .isConversion()) {
    SgExpression *callee = convertObject(object, function->get_declaration());
    return SageBuilder::buildFunctionCallExp(
        callee, calledType(callee->get_type())->get_return_type(), arguments);
  }
  return buildCallOf(function, surface, object, arguments);
}

SgExpression *DirectiveOperators::buildArrowBase(SgExpression *object) const {
  while (isSgClassType(valueType(object->get_type())) != nullptr) {
    object = build(SgFunctionCallExp::e_arrow_operator_surface, object);
    if (object == nullptr)
      fail("the object has no 'operator->'");
  }
  return object;
}
