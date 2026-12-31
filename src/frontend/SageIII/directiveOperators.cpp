#include "directiveOperators.h"

#include "builtInOperators.h"
#include "directiveExpressions.h"
#include "functionTemplates.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

using Surface = DirectiveOperators::Surface;

[[noreturn]] void fail(const std::string &message) {
  std::cerr << "REX_OMP_AST_INVARIANT[operator-call]: " << message << '\n';
  ROSE_ABORT();
}

[[noreturn]] void failCall(const std::string &message) {
  std::cerr << "REX_OMP_AST_INVARIANT[overloaded-call]: " << message << '\n';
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
  case SgFunctionCallExp::e_binary_comma:
    return "operator,";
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

// Nothing if the function doesn't take the operands. For a template, the
// conversions are those of the best instance. The block is the one that
// declares the function, or null.
std::optional<ArgumentConversions>
conversionsTo(const DirectiveNames::OperatorFunction &candidate,
              Surface surface, const CallArguments &operands,
              const DirectiveNames &names, SgScopeStatement *block = nullptr) {
  SgFunctionDeclaration *function = candidate.symbol->get_declaration();
  ArgumentConversions conversions;
  if (candidate.definition != nullptr)
    conversions.push_back(SageInterface::isStatic(function)
                              ? ArgumentConversion::toUnusedObject()
                              : ArgumentConversion::toObject(
                                    function->get_type(), candidate.definition,
                                    operands.front()));
  CallArguments arguments(operands.begin() + conversions.size(),
                          operands.end());
  const size_t count = arguments.size();
  // A postfix operator has an unused parameter.
  if (isPostfix(surface))
    arguments.push_back(CallArgument::zero());
  const std::optional<SgTypePtrList> parameters =
      parametersForArguments(function, arguments, names, block);
  if (!parameters)
    return std::nullopt;
  for (size_t index = 0; index < count; ++index)
    conversions.push_back(ArgumentConversion::toParameter(
        (*parameters)[index], arguments[index], names.directive()));
  if (!areAllPossible(conversions))
    return std::nullopt;
  return conversions;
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

bool isComparison(Surface surface) {
  switch (surface) {
  case SgFunctionCallExp::e_binary_equal:
  case SgFunctionCallExp::e_binary_not_equal:
  case SgFunctionCallExp::e_binary_less:
  case SgFunctionCallExp::e_binary_less_equal:
  case SgFunctionCallExp::e_binary_greater:
  case SgFunctionCallExp::e_binary_greater_equal:
  case SgFunctionCallExp::e_binary_spaceship:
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
      conversions.push_back(ArgumentConversion::toParameter(
          types[std::min(index, named)], operands[index + 1], directive));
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

// The functions that take the operands. Sage knows an instance of a template
// only if the program uses it, so none of them can be chosen.
struct Candidates {
  std::vector<Candidate> functions;
  // With the conversions of the best instance
  std::vector<Candidate> templates;
};

bool areAllCertain(const Candidate &candidate) {
  return std::all_of(candidate.conversions.begin(), candidate.conversions.end(),
                     [](const ArgumentConversion &conversion) {
                       return conversion.isCertain();
                     });
}

// The best function, or null if an instance of a template can be better, or if
// no function is better than all others
const Candidate *bestOf(const Candidates &candidates) {
  const auto best = bestFunction(candidates.functions, isBetter);
  if (best == candidates.functions.end())
    return nullptr;
  // The only function is the right one, because the program is valid.
  if (!areAllCertain(*best) &&
      candidates.functions.size() + candidates.templates.size() > 1)
    return nullptr;
  // An equally good instance of a template isn't better.
  const bool is_clear =
      std::none_of(candidates.templates.begin(), candidates.templates.end(),
                   [&best](const Candidate &other) {
                     return isOneBetter(other.conversions, best->conversions);
                   });
  return is_clear ? &*best : nullptr;
}

// Why there is no best function
std::string problemOf(const Candidates &candidates, const std::string &name) {
  if (candidates.functions.empty())
    return candidates.templates.empty()
               ? "no function '" + name + "' takes the arguments"
               : "'" + name + "' is a function template";
  if (!candidates.templates.empty())
    return "an instance of the function template '" + name +
           "' can be better than the other functions";
  if (!std::all_of(candidates.functions.begin(), candidates.functions.end(),
                   areAllCertain))
    return "a template that converts an argument, or the conversion of a "
           "vector, can decide which function '" +
           name + "' is";
  return "the call of '" + name + "' is ambiguous";
}

// Adds the functions with the name of the operator that take the operands.
void addFunctions(Surface surface, const CallArguments &operands,
                  Rewriting rewriting, const DirectiveNames &names,
                  Candidates &candidates) {
  std::vector<SgType *> types;
  for (const CallArgument &operand : operands)
    types.push_back(valueType(operand.type));
  const bool has_object =
      std::any_of(types.begin(), types.end(),
                  [](SgType *type) { return isSgClassType(type) != nullptr; });
  for (const DirectiveNames::OperatorFunction &candidate :
       names.operatorFunctions(functionName(surface), types)) {
    SgFunctionSymbol *function = candidate.symbol;
    const bool is_template = isFunctionTemplate(function->get_declaration());
    // The assignment of a class hides those of its base classes.
    if (surface == SgFunctionCallExp::e_binary_assign &&
        (candidate.definition == nullptr ||
         !SageInterface::isEquivalentType(
             candidate.definition->get_declaration()->get_type(),
             types.front())))
      continue;
    if (!has_object && !is_template && !takesEnumeration(function, types))
      continue;
    if (rewriting != Rewriting::none &&
        surface == SgFunctionCallExp::e_binary_equal &&
        !names.isRewriteTarget(candidate, types.front()))
      continue;
    std::optional<ArgumentConversions> conversions =
        conversionsTo(candidate, surface, operands, names);
    if (!conversions)
      continue;
    if (rewriting == Rewriting::swapped)
      std::reverse(conversions->begin(), conversions->end());
    (is_template ? candidates.templates : candidates.functions)
        .push_back({function, candidate.definition != nullptr,
                    std::move(*conversions), rewriting});
  }
}

// Adds the functions "operator==" and "operator<=>" that C++20 uses for the
// comparison.
void addRewrittenFunctions(Surface comparison, const CallArguments &operands,
                           const DirectiveNames &names,
                           Candidates &candidates) {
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

// Whether the operator has the type bool, like the built-in one, no matter
// which of the functions it uses
bool isTruth(Surface surface, const Candidates &candidates) {
  const auto returnsTruth = [](const Candidate &candidate) {
    if (candidate.function == nullptr)
      return true;
    const SgFunctionType *type =
        candidate.function->get_declaration()->get_type();
    return isSgTypeBool(valueType(type->get_return_type())) != nullptr;
  };
  return isComparison(surface) &&
         std::all_of(candidates.functions.begin(), candidates.functions.end(),
                     returnsTruth) &&
         std::all_of(candidates.templates.begin(), candidates.templates.end(),
                     returnsTruth);
}

// The best function for the operands. It is null if the operator has its
// built-in meaning. For a comparison by an instance of a template, it is one of
// the templates that can have this instance.
Candidate findFunction(Surface surface, const CallArguments &operands,
                       const DirectiveNames &names, bool can_rewrite) {
  const std::string name = functionName(surface);
  Candidates candidates;
  addFunctions(surface, operands, Rewriting::none, names, candidates);
  if (can_rewrite)
    addRewrittenFunctions(surface, operands, names, candidates);
  if (surface == SgFunctionCallExp::e_call_operator_surface)
    addConvertedFunctions(operands, names.directive(), candidates.functions);
  if (!candidates.functions.empty()) {
    addBuiltInOperator(surface, operands, names.directive(),
                       candidates.functions);
    if (const Candidate *best = bestOf(candidates))
      return *best;
    if (candidates.templates.empty())
      fail(problemOf(candidates, name));
  }
  if (candidates.templates.empty())
    return {nullptr, false, {}};
  if (!isTruth(surface, candidates))
    fail(problemOf(candidates, name));
  return candidates.templates.front();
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
  const bool is_three_way = surface == SgFunctionCallExp::e_binary_spaceship;
  if (isComparisonCategory(result))
    return is_three_way ? valueType(result) : truth;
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
  if (is_three_way)
    fail("the comparison of a number with 0 has a type of the standard "
         "library");
  return truth;
}

} // namespace

SgExpression *DirectiveOperators::build(Surface surface, SgExpression *left,
                                        SgExpression *right) const {
  if (!SageInterface::is_Cxx_language())
    return nullptr;
  CallArguments operands = {CallArgument(left)};
  if (right != nullptr)
    operands.emplace_back(right);
  if (std::any_of(
          operands.begin(), operands.end(), [](const CallArgument &operand) {
            return DirectiveExpressionTypes::isDependentValue(operand.type);
          }))
    return nullptr;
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
  // Sage doesn't know the instance, only what it returns.
  if (isFunctionTemplate(function->get_declaration()))
    return buildBuiltInOperation(surface, left, right,
                                 SageBuilder::buildBoolType());
  // As in ordinary code, Sage has no node for the call of the function.
  if (best.rewriting != Rewriting::none)
    return buildBuiltInOperation(surface, left, right,
                                 typeOfRewritten(surface, best, names_));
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
  while (isSgClassType(valueType(object->get_type())) != nullptr &&
         !DirectiveExpressionTypes::isDependentValue(object->get_type())) {
    object = build(SgFunctionCallExp::e_arrow_operator_surface, object);
    if (object == nullptr)
      fail("the object has no 'operator->'");
  }
  return object;
}

SgFunctionSymbol *DirectiveOperators::selectFunction(
    const DirectiveNames::CalledFunctions &called, const CallArgument *object,
    const SgExprListExp &arguments) const {
  const DirectiveNames::Functions &functions = called.functions;
  const std::string name = functions.front()->get_name().getString();
  CallArguments operands;
  for (SgExpression *argument : arguments.get_expressions()) {
    if (Rose::AST::isDependentType(argument->get_type()))
      failCall("p3c can't choose the function '" + name +
               "' for arguments that depend on a template");
    operands.emplace_back(argument);
  }
  // All are members of a class or none is. Those of base classes that a using
  // declaration names count as members of the object's class.
  SgClassDefinition *definition = nullptr;
  if (isSgMemberFunctionSymbol(functions.front()) != nullptr) {
    SgType *type = object != nullptr ? valueType(object->type) : nullptr;
    if (auto *class_type = isSgClassType(type))
      definition = isSgClassDeclaration(
                       class_type->get_declaration()->get_definingDeclaration())
                       ->get_definition();
    else
      definition = isSgClassDefinition(
          functions.front()->get_declaration()->get_scope());
    // Without an object, only a static function can be the right one.
    operands.insert(operands.begin(),
                    object != nullptr
                        ? *object
                        : CallArgument(SageBuilder::buildReferenceType(
                              definition->get_declaration()->get_type())));
  }
  Candidates candidates;
  for (SgFunctionSymbol *function : functions) {
    std::optional<ArgumentConversions> conversions = conversionsTo(
        {function, definition}, SgFunctionCallExp::e_no_operator_surface,
        operands, names_, called.block);
    if (conversions)
      (isFunctionTemplate(function->get_declaration()) ? candidates.templates
                                                       : candidates.functions)
          .push_back(
              {function, definition != nullptr, std::move(*conversions)});
  }
  if (const Candidate *best = bestOf(candidates))
    return best->function;
  failCall(problemOf(candidates, name));
}
