#include "argumentConversions.h"

#include "functionTemplates.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "abiStuff.h"
#include "sage3basic.h"
#include "sageBuilder.h"

using SageInterface::differOnlyInQualifiers;

namespace {

// The type of the value that an expression of the type refers to
SgType *valueType(SgType *type) {
  return Rose::AST::unspelledType(Rose::AST::referencedType(type));
}

SgPointerType *decayedPointerType(SgType *type) {
  if (auto *array = isSgArrayType(type))
    return SageBuilder::buildPointerType(array->get_base_type());
  if (isSgFunctionType(type) != nullptr)
    return SageBuilder::buildPointerType(type);
  return isSgPointerType(type);
}

// Whether the values of the type are vectors, or refer to them
bool hasVectors(SgType *type) {
  while (true) {
    type = Rose::AST::referencedType(type);
    if (Rose::AST::isVectorType(type))
      return true;
    type = Rose::AST::unspelledType(type);
    if (auto *pointer = isSgPointerType(type))
      type = pointer->get_base_type();
    else if (auto *array = isSgArrayType(type))
      type = array->get_base_type();
    else
      return false;
  }
}

// Null for other types
SgEnumDeclaration *enumeration(SgType *type) {
  auto *named = isSgEnumType(type);
  if (named == nullptr)
    return nullptr;
  SgDeclarationStatement *declaration = named->get_declaration();
  if (auto *definition = declaration->get_definingDeclaration())
    declaration = definition;
  return isSgEnumDeclaration(declaration);
}

bool isScopedEnum(SgType *type) {
  SgEnumDeclaration *declaration = enumeration(type);
  return declaration != nullptr && declaration->get_isScopedEnum();
}

bool isArithmetic(SgType *type) {
  return type->isIntegerType() || type->isFloatType() ||
         (isSgEnumType(type) != nullptr && !isScopedEnum(type));
}

SgClassDefinition *classDefinition(SgType *type) {
  auto *object = isSgClassType(type);
  auto *declaration =
      object != nullptr
          ? isSgClassDeclaration(
                object->get_declaration()->get_definingDeclaration())
          : nullptr;
  return declaration != nullptr ? declaration->get_definition() : nullptr;
}

bool derivesFrom(SgType *derived, SgType *base) {
  SgClassDefinition *definition = classDefinition(derived);
  auto *base_type = isSgClassType(base);
  return definition != nullptr && base_type != nullptr &&
         SageInterface::derivesFrom(
             definition, isSgClassDeclaration(base_type->get_declaration()));
}

// Every expression with the type of a function is an lvalue.
bool isFunction(SgType *type) {
  return isSgFunctionType(valueType(type)) != nullptr;
}

bool throwsNothing(SgFunctionType *function) {
  if (SgFunctionType *signature = function->get_semantic_signature())
    function = signature;
  switch (function->get_exception_specification_kind()) {
  case SgFunctionType::e_exception_dynamic_none:
  case SgFunctionType::e_exception_nothrow:
  case SgFunctionType::e_exception_noexcept:
  case SgFunctionType::e_exception_noexcept_true:
    return true;
  default:
    return false;
  }
}

// Whether a pointer to the first function is also one to the second type. The
// class of a member function belongs to the type of the pointer.
bool isSimilarFunction(SgFunctionType *from, SgFunctionType *to) {
  if (throwsNothing(to) && !throwsNothing(from))
    return false;
  const auto specifiers = [](SgFunctionType *function) {
    auto *member = isSgMemberFunctionType(function);
    return member != nullptr ? member->get_mfunc_specifier() : 0;
  };
  const SgTypePtrList &from_types = from->get_arguments();
  const SgTypePtrList &to_types = to->get_arguments();
  return specifiers(from) == specifiers(to) &&
         SageInterface::isEquivalentType(from->get_return_type(),
                                         to->get_return_type()) &&
         std::equal(from_types.begin(), from_types.end(), to_types.begin(),
                    to_types.end(), SageInterface::isEquivalentType);
}

// Whether both are pointers to objects, or to members of the same class
bool areSamePointers(SgPointerType *first, SgPointerType *second) {
  auto *member = isSgPointerMemberType(first);
  auto *other_member = isSgPointerMemberType(second);
  return (member == nullptr) == (other_member == nullptr) &&
         (member == nullptr ||
          differOnlyInQualifiers(member->get_class_type(),
                                 other_member->get_class_type()));
}

bool haveSameBounds(SgArrayType *first, SgArrayType *second) {
  return SageInterface::templateExpressionEquivalence(first->get_index(),
                                                      second->get_index());
}

// Whether only the first array has a bound
bool losesBound(SgArrayType *from, SgArrayType *to) {
  return from->get_index() != nullptr && to->get_index() == nullptr;
}

// Whether the first type becomes the second one when arrays behind pointers
// lose their bounds. C++20 introduced this conversion.
bool losesBounds(SgType *from, SgType *to) {
  from = Rose::AST::unspelledType(from);
  to = Rose::AST::unspelledType(to);
  auto *from_array = isSgArrayType(from);
  auto *to_array = isSgArrayType(to);
  if (from_array != nullptr && to_array != nullptr)
    return losesBound(from_array, to_array) ||
           losesBounds(from_array->get_base_type(), to_array->get_base_type());
  auto *from_pointer = isSgPointerType(from);
  auto *to_pointer = isSgPointerType(to);
  return from_pointer != nullptr && to_pointer != nullptr &&
         losesBounds(from_pointer->get_base_type(),
                     to_pointer->get_base_type());
}

// Whether the types are the same apart from qualifiers at all levels and from
// bounds of arrays
bool areSimilar(SgType *first, SgType *second) {
  first = Rose::AST::unspelledType(first);
  second = Rose::AST::unspelledType(second);
  auto *array = isSgArrayType(first);
  auto *other_array = isSgArrayType(second);
  if (array != nullptr && other_array != nullptr)
    return (haveSameBounds(array, other_array) ||
            losesBound(array, other_array) || losesBound(other_array, array)) &&
           areSimilar(array->get_base_type(), other_array->get_base_type());
  auto *pointer = isSgPointerType(first);
  auto *other_pointer = isSgPointerType(second);
  if (pointer != nullptr && other_pointer != nullptr)
    return areSamePointers(pointer, other_pointer) &&
           areSimilar(pointer->get_base_type(), other_pointer->get_base_type());
  return differOnlyInQualifiers(first, second);
}

// Whether a pointer to an object of the first type is also one to the second
// type, which can have more qualifiers and arrays without bounds. Below a
// pointer that isn't constant, neither is possible.
bool isSimilarPointee(SgType *from, SgType *to, bool can_change) {
  const TypeQualifiers source = TypeQualifiers::of(from);
  const TypeQualifiers target = TypeQualifiers::of(to);
  if (!target.includes(source) || (!can_change && !source.includes(target)))
    return false;
  if (differOnlyInQualifiers(from, to))
    return true;
  auto *from_function = isSgFunctionType(Rose::AST::unspelledType(from));
  auto *to_function = isSgFunctionType(Rose::AST::unspelledType(to));
  if (from_function != nullptr && to_function != nullptr)
    return isSimilarFunction(from_function, to_function);
  auto *from_array = isSgArrayType(Rose::AST::unspelledType(from));
  auto *to_array = isSgArrayType(Rose::AST::unspelledType(to));
  if (from_array != nullptr && to_array != nullptr)
    return (haveSameBounds(from_array, to_array) ||
            (can_change && losesBound(from_array, to_array))) &&
           isSimilarPointee(from_array->get_base_type(),
                            to_array->get_base_type(), can_change);
  auto *from_pointer = isSgPointerType(Rose::AST::unspelledType(from));
  auto *to_pointer = isSgPointerType(Rose::AST::unspelledType(to));
  return from_pointer != nullptr && to_pointer != nullptr &&
         areSamePointers(from_pointer, to_pointer) &&
         isSimilarPointee(from_pointer->get_base_type(),
                          to_pointer->get_base_type(),
                          can_change && target.is_const);
}

// Whether a reference to the second type can refer to an object or function of
// the first type
bool isCompatible(SgType *from, SgType *to) {
  return isSimilarPointee(from, to, true) ||
         (TypeQualifiers::of(to).includes(TypeQualifiers::of(from)) &&
          derivesFrom(Rose::AST::unspelledType(from),
                      Rose::AST::unspelledType(to)));
}

// Whether a conversion of the same object to the first type is better, because
// it is closer in the hierarchy of the classes. A pointer to void is the worst.
bool isCloser(SgType *first, SgType *second) {
  auto *first_member = isSgPointerMemberType(first);
  auto *second_member = isSgPointerMemberType(second);
  // A member of a class is one of its derived classes, too.
  if (first_member != nullptr && second_member != nullptr)
    return derivesFrom(valueType(second_member->get_class_type()),
                       valueType(first_member->get_class_type()));
  auto *first_pointer = isSgPointerType(first);
  auto *second_pointer = isSgPointerType(second);
  if (first_pointer != nullptr && second_pointer != nullptr) {
    first = Rose::AST::unspelledType(first_pointer->get_base_type());
    second = Rose::AST::unspelledType(second_pointer->get_base_type());
    if (isSgTypeVoid(second) != nullptr)
      return isSgTypeVoid(first) == nullptr;
  }
  return derivesFrom(first, second);
}

// Whether the function is a template or an instance of one. A member of a class
// template is neither, although Sage has a template without parameters for it.
bool isFromTemplate(SgMemberFunctionDeclaration *function) {
  auto *declaration = isSgTemplateMemberFunctionDeclaration(function);
  if (auto *instance = isSgTemplateInstantiationMemberFunctionDecl(function))
    declaration = instance->get_templateDeclaration();
  return declaration != nullptr &&
         !declaration->get_templateParameters().empty();
}

enum class Members { functions, templates };

// The member functions that aren't made from templates, also those that the
// compiler adds, or the templates
std::vector<SgMemberFunctionDeclaration *>
memberFunctions(SgClassDefinition *definition, Members members) {
  std::vector<SgMemberFunctionDeclaration *> functions;
  for (SgStatement *statement : statementsOf(definition)) {
    auto *function = isSgMemberFunctionDeclaration(statement);
    if (function == nullptr ||
        (members == Members::templates ? !isFunctionTemplate(function)
                                       : isFromTemplate(function)))
      continue;
    function = isSgMemberFunctionDeclaration(
        function->get_firstNondefiningDeclaration());
    if (std::find(functions.begin(), functions.end(), function) ==
        functions.end())
      functions.push_back(function);
  }
  return functions;
}

// The conversion functions of the class and its base classes. One of a base
// class is hidden by one with the same type.
std::vector<SgMemberFunctionDeclaration *>
conversionFunctions(SgClassDefinition *definition, Members members) {
  std::vector<SgMemberFunctionDeclaration *> functions;
  for (SgMemberFunctionDeclaration *function :
       memberFunctions(definition, members))
    if (function->get_specialFunctionModifier().isConversion())
      functions.push_back(function);
  const size_t own = functions.size();
  for (SgBaseClass *base : definition->get_inheritances()) {
    SgClassDefinition *base_definition =
        base->get_base_class() != nullptr
            ? classDefinition(base->get_base_class()->get_type())
            : nullptr;
    if (base_definition == nullptr)
      continue;
    for (SgMemberFunctionDeclaration *function :
         conversionFunctions(base_definition, members)) {
      const auto has_same_type = [function](SgFunctionDeclaration *other) {
        return SageInterface::isEquivalentType(
            function->get_type()->get_return_type(),
            other->get_type()->get_return_type());
      };
      // A virtual base class has the same functions for several classes.
      if (std::none_of(functions.begin(), functions.begin() + own,
                       has_same_type) &&
          std::find(functions.begin(), functions.end(), function) ==
              functions.end())
        functions.push_back(function);
    }
  }
  return functions;
}

// The constructors of the class, also those that it inherits by a using
// declaration. The implicit ones are left out: they copy objects, or stand for
// an inherited constructor without having its default arguments.
std::vector<SgMemberFunctionDeclaration *>
constructorsOf(SgClassDefinition *definition, Members members) {
  std::vector<SgMemberFunctionDeclaration *> constructors;
  for (SgMemberFunctionDeclaration *function :
       memberFunctions(definition, members))
    if (function->get_specialFunctionModifier().isConstructor() &&
        function->get_frontend_declaration_origin() !=
            SgFunctionDeclaration::e_frontend_declaration_implicit)
      constructors.push_back(function);
  for (SgStatement *statement : statementsOf(definition)) {
    auto *used = isSgUsingDeclarationStatement(statement);
    if (used == nullptr || !used->get_is_inheriting_constructor())
      continue;
    // The scope of the name is the base class.
    auto *base = isSgClassDefinition(used->get_initializedName()->get_scope());
    if (base == nullptr)
      continue;
    for (SgMemberFunctionDeclaration *function :
         constructorsOf(base, members)) {
      const SgTypePtrList &parameters = function->get_type()->get_arguments();
      // The ones that copy and move the base class are not inherited.
      const bool copies =
          !parameters.empty() &&
          classDefinition(valueType(parameters.front())) == base;
      const bool is_hidden = std::any_of(
          constructors.begin(), constructors.end(), [function](auto *other) {
            return haveSameParameters(function, other);
          });
      if (!copies && !is_hidden)
        constructors.push_back(function);
    }
  }
  return constructors;
}

struct ObjectConversion {
  SgMemberFunctionDeclaration *function;
  // First the one of the object whose function is called, then the one of the
  // result
  ArgumentConversions conversions;
};

bool areAllCertain(const ObjectConversion &conversion) {
  return std::all_of(
      conversion.conversions.begin(), conversion.conversions.end(),
      [](const ArgumentConversion &part) { return part.isCertain(); });
}

// The functions, or templates of them, that convert the object without a cast.
// They count as members of its class.
std::vector<ObjectConversion> objectConversions(const CallArgument &object,
                                                Members members) {
  std::vector<ObjectConversion> result;
  SgClassDefinition *definition = classDefinition(valueType(object.type));
  if (definition == nullptr)
    return result;
  for (SgMemberFunctionDeclaration *function :
       conversionFunctions(definition, members)) {
    const ArgumentConversion conversion =
        ArgumentConversion::toObject(function->get_type(), definition, object);
    if (!function->get_functionModifier().isExplicit() &&
        conversion.isPossible())
      result.push_back({function, {conversion}});
  }
  return result;
}

// What one operand of "?:" becomes because of the other one's type
struct ConditionalConversion {
  // Null if it can't have the type
  SgType *type = nullptr;
  // Null if it needs none
  SgFunctionDeclaration *function = nullptr;
};

ConditionalConversion conversionToOther(SgExpression *operand,
                                        SgExpression *other, SgNode *target) {
  const CallArgument argument(operand);
  SgType *type = Rose::AST::referencedType(other->get_type());
  if (other->isLValue()) {
    const ArgumentConversion conversion = ArgumentConversion::toParameter(
        SageBuilder::buildReferenceType(type), argument, target);
    if (conversion.isCertain() && conversion.bindsDirectly())
      return {type, conversion.conversionFunction()};
  }
  SgType *from = valueType(operand->get_type());
  SgType *to = valueType(type);
  if (derivesFrom(to, from))
    return {};
  if (derivesFrom(from, to)) {
    const bool has_qualifiers = TypeQualifiers::of(type).includes(
        TypeQualifiers::of(Rose::AST::referencedType(operand->get_type())));
    return {has_qualifiers ? type : nullptr};
  }
  if (SgPointerType *pointer = decayedPointerType(to))
    to = pointer;
  const ArgumentConversion conversion =
      ArgumentConversion::toParameter(to, argument, target);
  if (!conversion.isPossible() || !conversion.isCertain())
    return {};
  return {isSgClassType(to) != nullptr ? type : to,
          conversion.conversionFunction()};
}

// The type to which references to objects of both types can be converted behind
// a pointer
struct CombinedType {
  // Null if there is none
  SgType *type = nullptr;
  // Whether it has qualifiers that one of the two lacks, or lacks the bound of
  // an array. All pointers to it must be constant then.
  bool changes = false;
};

CombinedType combinedType(SgType *first, SgType *second) {
  SgType *type = Rose::AST::unspelledType(first);
  SgType *other = Rose::AST::unspelledType(second);
  auto *array = isSgArrayType(type);
  auto *other_array = isSgArrayType(other);
  auto *pointer = isSgPointerType(type);
  auto *other_pointer = isSgPointerType(other);
  CombinedType result{type, false};
  if (differOnlyInQualifiers(type, other)) {
    // Only the qualifiers can differ.
  } else if (array != nullptr && other_array != nullptr) {
    const bool loses_bound =
        losesBound(array, other_array) || losesBound(other_array, array);
    if (!loses_bound && !haveSameBounds(array, other_array))
      return {};
    result = combinedType(array->get_base_type(), other_array->get_base_type());
    result.changes |= loses_bound;
    if (result.type != nullptr)
      result.type = SageBuilder::buildArrayType(
          result.type, !loses_bound && array->get_index() != nullptr
                           ? SageInterface::copyExpression(array->get_index())
                           : nullptr);
    return result;
  } else if (pointer != nullptr && other_pointer != nullptr) {
    if (!areSamePointers(pointer, other_pointer))
      return {};
    result =
        combinedType(pointer->get_base_type(), other_pointer->get_base_type());
    if (result.type == nullptr)
      return {};
    if (auto *member = isSgPointerMemberType(pointer))
      result.type = SageBuilder::buildPointerMemberType(
          result.type, member->get_class_type());
    else
      result.type = SageBuilder::buildPointerType(result.type);
  } else {
    return {};
  }
  const TypeQualifiers qualifiers = TypeQualifiers::of(first);
  const TypeQualifiers other_qualifiers = TypeQualifiers::of(second);
  const TypeQualifiers all = {
      qualifiers.is_const || other_qualifiers.is_const || result.changes,
      qualifiers.is_volatile || other_qualifiers.is_volatile};
  result.changes |=
      !qualifiers.includes(all) || !other_qualifiers.includes(all);
  result.type =
      SageInterface::addQualifiers(result.type, all.is_const, all.is_volatile);
  return result;
}

} // namespace

bool haveSameParameters(SgFunctionDeclaration *first,
                        SgFunctionDeclaration *second) {
  const SgTypePtrList &types = first->get_type()->get_arguments();
  const SgTypePtrList &others = second->get_type()->get_arguments();
  return isFunctionTemplate(first) == isFunctionTemplate(second) &&
         std::equal(types.begin(), types.end(), others.begin(), others.end(),
                    SageInterface::isEquivalentType);
}

bool isHiding(SgFunctionDeclaration *own, SgFunctionDeclaration *used) {
  if (!haveSameParameters(own, used))
    return false;
  if (SageInterface::isStatic(own) || SageInterface::isStatic(used))
    return true;
  auto *type = isSgMemberFunctionType(own->get_type());
  auto *other = isSgMemberFunctionType(used->get_type());
  ROSE_ASSERT(type != nullptr && other != nullptr);
  const auto isForAnyValue = [](SgMemberFunctionType *function) {
    return !function->isLvalueReferenceFunc() &&
           !function->isRvalueReferenceFunc();
  };
  return type->isConstFunc() == other->isConstFunc() &&
         type->isVolatileFunc() == other->isVolatileFunc() &&
         (isForAnyValue(type) || isForAnyValue(other) ||
          type->isLvalueReferenceFunc() == other->isLvalueReferenceFunc());
}

bool isBeforeCxx20(SgNode *target) {
  const auto standard =
      SageInterface::getEnclosingSourceFile(target)->get_standard();
  return standard == SgFile::e_default_standard ||
         standard < SgFile::e_cxx20_standard;
}

SgType *promotedBitField(SgExpression *expression) {
  if (auto *member = isSgDotExp(expression))
    return promotedBitField(member->get_rhs_operand());
  if (auto *member = isSgArrowExp(expression))
    return promotedBitField(member->get_rhs_operand());
  if (auto *comma = isSgCommaOpExp(expression))
    return promotedBitField(comma->get_rhs_operand());
  if (isSgAssignOp(expression) != nullptr ||
      isSgCompoundAssignOp(expression) != nullptr)
    return promotedBitField(isSgBinaryOp(expression)->get_lhs_operand());
  if (isSgPlusPlusOp(expression) != nullptr ||
      isSgMinusMinusOp(expression) != nullptr) {
    auto *step = isSgUnaryOp(expression);
    return step->get_mode() == SgUnaryOp::prefix
               ? promotedBitField(step->get_operand())
               : nullptr;
  }
  auto *reference = isSgVarRefExp(expression);
  if (reference == nullptr)
    return nullptr;
  SgVariableDefinition *definition =
      reference->get_symbol()->get_declaration()->get_definition();
  SgExpression *bits =
      definition != nullptr ? definition->get_bitfield() : nullptr;
  SgType *type = valueType(expression->get_type());
  if (bits == nullptr ||
      (isSgEnumType(type) != nullptr && SageInterface::is_Cxx_language()))
    return nullptr;
  // The width can depend on a template.
  const auto width = SageInterface::evaluateConstIntegerExpression(bits);
  if (!width.hasValue_)
    return nullptr;
  SgType *integer = SageBuilder::buildIntType();
  bool is_unsigned = false;
  unsigned integer_width = 0;
  SageInterface::requireTargetIntegerDomain(integer, definition, is_unsigned,
                                            integer_width);
  if (width.value_ < integer_width)
    return integer;
  if (width.value_ > integer_width)
    return nullptr;
  unsigned type_width = 0;
  SageInterface::requireTargetIntegerDomain(type, definition, is_unsigned,
                                            type_width);
  return is_unsigned ? SageBuilder::buildUnsignedIntType() : integer;
}

CallArgument::CallArgument(SgExpression *expression)
    : type(expression->get_type()),
      is_lvalue(expression->isLValue() || isFunction(expression->get_type())),
      is_null_pointer_constant(false),
      promoted_bit_field(promotedBitField(expression)) {
  switch (expression->variantT()) {
  case V_SgIntVal:
  case V_SgUnsignedIntVal:
  case V_SgLongIntVal:
  case V_SgUnsignedLongVal:
  case V_SgLongLongIntVal:
  case V_SgUnsignedLongLongIntVal:
    is_null_pointer_constant =
        SageInterface::getIntegerConstantValue(isSgValueExp(expression)) == 0;
    break;
  default:
    break;
  }
}

CallArgument::CallArgument(SgType *result)
    : type(result),
      is_lvalue(isSgReferenceType(Rose::AST::unspelledType(result)) !=
                    nullptr ||
                isFunction(result)),
      is_null_pointer_constant(false) {}

CallArgument CallArgument::zero() {
  CallArgument result(SageBuilder::buildIntType());
  result.is_null_pointer_constant = true;
  return result;
}

TypeQualifiers TypeQualifiers::of(SgType *type) {
  while (auto *array = isSgArrayType(Rose::AST::unspelledType(type)))
    type = array->get_base_type();
  return {SageInterface::isConstType(type),
          SageInterface::isVolatileType(type)};
}

ArgumentConversion ArgumentConversion::toEllipsis() {
  ArgumentConversion result;
  result.rank_ = Rank::ellipsis;
  return result;
}

ArgumentConversion ArgumentConversion::toUnusedObject() {
  ArgumentConversion result;
  result.rank_ = Rank::exact;
  result.binding_ = Binding::unused_object;
  return result;
}

ArgumentConversion ArgumentConversion::toObject(SgFunctionType *function,
                                                SgClassDefinition *definition,
                                                const CallArgument &object) {
  ArgumentConversion result;
  SgType *from = valueType(object.type);
  result.type_ = definition->get_declaration()->get_type();
  result.rank_ = differOnlyInQualifiers(result.type_, from) ? Rank::exact
                                                            : Rank::conversion;
  result.binding_ = Binding::object;
  auto *member = isSgMemberFunctionType(function);
  ROSE_ASSERT(member != nullptr);
  const TypeQualifiers source =
      TypeQualifiers::of(Rose::AST::referencedType(object.type));
  result.qualifiers_ = {member->isConstFunc(), member->isVolatileFunc()};
  if (member->isLvalueReferenceFunc())
    result.binding_ = Binding::lvalue_reference;
  else if (member->isRvalueReferenceFunc())
    result.binding_ = Binding::rvalue_reference;
  result.bind(source, object.is_lvalue, /*is_related=*/true,
              /*is_compatible=*/true);
  return result;
}

void ArgumentConversion::bind(const TypeQualifiers &source, bool is_lvalue,
                              bool is_related, bool is_compatible) {
  const bool is_for_temporaries =
      qualifiers_.is_const && !qualifiers_.is_volatile;
  // Otherwise the reference refers to a new object.
  if (is_related && !qualifiers_.includes(source))
    rank_ = Rank::none;
  const bool is_argument = is_compatible && is_lvalue;
  if (binding_ == Binding::lvalue_reference) {
    if (!is_argument && !is_for_temporaries)
      rank_ = Rank::none;
    is_direct_ = is_argument && isPossible();
  } else if (binding_ == Binding::rvalue_reference && is_related && is_lvalue &&
             isSgFunctionType(type_) == nullptr) {
    rank_ = Rank::none;
  }
}

void ArgumentConversion::convertPointer(SgPointerType *to, SgType *from,
                                        bool is_null_pointer_constant) {
  if (is_null_pointer_constant || isSgTypeNullptr(from) != nullptr) {
    rank_ = Rank::conversion;
    is_null_pointer_ = true;
    return;
  }
  SgPointerType *pointer = decayedPointerType(from);
  if (pointer == nullptr)
    return;
  auto *to_member = isSgPointerMemberType(to);
  auto *from_member = isSgPointerMemberType(pointer);
  if ((to_member == nullptr) != (from_member == nullptr))
    return;
  SgType *object = to->get_base_type();
  SgType *source = pointer->get_base_type();
  adds_qualifiers_ = !isSimilarPointee(object, source, true);
  const bool is_similar = isSimilarPointee(source, object, true);
  if (to_member != nullptr) {
    // A member of a class is one of its derived classes, too.
    SgType *to_owner = valueType(to_member->get_class_type());
    SgType *from_owner = valueType(from_member->get_class_type());
    if (is_similar && differOnlyInQualifiers(to_owner, from_owner))
      rank_ = Rank::exact;
    else if (is_similar && derivesFrom(to_owner, from_owner))
      rank_ = Rank::conversion;
    return;
  }
  if (is_similar) {
    rank_ = Rank::exact;
    return;
  }
  SgType *object_value = Rose::AST::unspelledType(object);
  SgType *source_value = Rose::AST::unspelledType(source);
  if (TypeQualifiers::of(object).includes(TypeQualifiers::of(source)) &&
      (derivesFrom(source_value, object_value) ||
       (isSgTypeVoid(object_value) != nullptr &&
        isSgFunctionType(source_value) == nullptr)))
    rank_ = Rank::conversion;
}

void ArgumentConversion::convertValue(SgType *to, SgType *from,
                                      const CallArgument &argument,
                                      SgNode *target) {
  if (derivesFrom(from, to)) {
    rank_ = Rank::conversion;
  } else if (differOnlyInQualifiers(from, to) ||
             isSimilarPointee(from, to, true)) {
    rank_ = Rank::exact;
  } else if (isSgTypeNullptr(to) != nullptr) {
    rank_ = argument.is_null_pointer_constant ? Rank::conversion : Rank::none;
  } else if (isSgTypeBool(to) != nullptr &&
             decayedPointerType(from) != nullptr) {
    rank_ = Rank::conversion;
    is_pointer_to_bool_ = true;
  } else if (isArithmetic(to) && isSgEnumType(to) == nullptr &&
             isArithmetic(from)) {
    SgEnumDeclaration *declaration = enumeration(from);
    is_enumeration_to_underlying_ =
        declaration != nullptr &&
        declaration->get_underlying_type_source_spelled() &&
        differOnlyInQualifiers(to, declaration->get_field_type());
    // C and C++ don't promote a _BitInt.
    const bool is_promotion =
        is_enumeration_to_underlying_ ||
        (from->isFloatType()
             ? isSgTypeFloat(from) != nullptr && isSgTypeDouble(to) != nullptr
             : isSgTypeBitInt(from) == nullptr &&
                   differOnlyInQualifiers(
                       to,
                       argument.promoted_bit_field != nullptr
                           ? argument.promoted_bit_field
                           : SageInterface::usualArithmeticConversionType(
                                 from, SageBuilder::buildIntType(), target)));
    rank_ = is_promotion ? Rank::promotion : Rank::conversion;
  }
}

ArgumentConversion ArgumentConversion::standard(SgType *parameter,
                                                const CallArgument &argument,
                                                SgNode *target) {
  ArgumentConversion result;
  SgType *spelled = Rose::AST::unspelledType(parameter);
  if (isSgReferenceType(spelled) != nullptr)
    result.binding_ = Binding::lvalue_reference;
  else if (isSgRvalueReferenceType(spelled) != nullptr)
    result.binding_ = Binding::rvalue_reference;
  result.type_ = valueType(parameter);
  if (result.binding_ != Binding::none)
    result.qualifiers_ =
        TypeQualifiers::of(Rose::AST::referencedType(parameter));

  SgType *from = valueType(argument.type);
  if (isSgClassType(from) == nullptr &&
      isSgClassType(result.type_) == nullptr &&
      (hasVectors(parameter) || hasVectors(argument.type)) &&
      !differOnlyInQualifiers(Rose::AST::referencedType(parameter),
                              Rose::AST::referencedType(argument.type))) {
    result.rank_ = Rank::conversion;
    result.is_certain_ = false;
    return result;
  }
  if (losesBounds(from, result.type_) && isBeforeCxx20(target))
    return result;
  if (auto *pointer = isSgPointerType(result.type_))
    result.convertPointer(pointer, from, argument.is_null_pointer_constant);
  else
    result.convertValue(result.type_, from, argument, target);
  if (result.isPossible() && result.binding_ != Binding::none) {
    SgType *object = Rose::AST::referencedType(argument.type);
    result.bind(TypeQualifiers::of(object), argument.is_lvalue,
                areSimilar(from, result.type_) ||
                    derivesFrom(from, result.type_),
                isCompatible(object, Rose::AST::referencedType(parameter)));
  }
  return result;
}

void ArgumentConversion::useConversionFunction(SgType *parameter,
                                               const CallArgument &argument,
                                               SgNode *target) {
  const auto conversionsBy = [&](Members members) {
    std::vector<ObjectConversion> functions;
    for (ObjectConversion &candidate : objectConversions(argument, members)) {
      SgType *result = candidate.function->get_type()->get_return_type();
      if (members == Members::templates) {
        if (!canConvertTo(candidate.function, parameter))
          continue;
        // The instance returns what the parameter needs.
        SgType *object = Rose::AST::referencedType(parameter);
        result = isSgReferenceType(Rose::AST::unspelledType(result)) != nullptr
                     ? SageBuilder::buildReferenceType(object)
                     : object;
      }
      candidate.conversions.push_back(
          standard(parameter, CallArgument(result), target));
      if (candidate.conversions.back().isPossible())
        functions.push_back(candidate);
    }
    return functions;
  };
  const std::vector<ObjectConversion> functions =
      conversionsBy(Members::functions);
  const std::vector<ObjectConversion> templates =
      conversionsBy(Members::templates);
  if (functions.empty() && templates.empty())
    return;
  rank_ = Rank::user_defined;
  is_certain_ = std::any_of(functions.begin(), functions.end(), areAllCertain);
  // The conversion of the result counts only for equally good objects.
  const auto isBetter = [](const ObjectConversion &first,
                           const ObjectConversion &second) {
    const ArgumentConversion &object = first.conversions.front();
    const ArgumentConversion &other = second.conversions.front();
    return object.isBetterThan(other) ||
           (!other.isBetterThan(object) &&
            first.conversions.back().isBetterThan(second.conversions.back()));
  };
  const auto best = bestFunction(functions, isBetter);
  const bool is_clear = best != functions.end() && areAllCertain(*best) &&
                        std::none_of(templates.begin(), templates.end(),
                                     [&](const ObjectConversion &other) {
                                       return isBetter(other, *best);
                                     });
  const ObjectConversion &used =
      is_clear ? *best : (functions.empty() ? templates : functions).front();
  function_ = is_clear ? used.function : nullptr;
  second_ = std::make_shared<const ArgumentConversion>(used.conversions.back());
}

void ArgumentConversion::useConstructor(SgType *parameter,
                                        const CallArgument &argument,
                                        SgNode *target) {
  SgClassDefinition *definition = classDefinition(type_);
  // A reference must be able to refer to the new object.
  const ArgumentConversion second =
      standard(parameter, CallArgument(type_), target);
  if (definition == nullptr || !second.isPossible())
    return;
  const DirectiveNames names(target);
  const auto conversionsBy = [&](Members members) {
    std::vector<ObjectConversion> functions;
    for (SgMemberFunctionDeclaration *constructor :
         constructorsOf(definition, members)) {
      if (constructor->get_functionModifier().isExplicit())
        continue;
      const std::optional<CallSignature> signature =
          signatureForArguments(constructor, {argument}, names, nullptr);
      if (!signature)
        continue;
      SgType *type = signature->parameters.front();
      const ArgumentConversion conversion =
          isSgTypeEllipse(type) != nullptr ? toEllipsis()
                                           : standard(type, argument, target);
      if (conversion.isPossible())
        functions.push_back({constructor, {conversion}});
    }
    return functions;
  };
  const std::vector<ObjectConversion> functions =
      conversionsBy(Members::functions);
  const std::vector<ObjectConversion> templates =
      conversionsBy(Members::templates);
  if (functions.empty() && templates.empty())
    return;
  const auto best = bestFunction(functions);
  // A conversion function would be equally good.
  const bool is_clear =
      !isPossible() && best != functions.end() && areAllCertain(*best) &&
      std::none_of(templates.begin(), templates.end(),
                   [&best](const ObjectConversion &other) {
                     return isOneBetter(other.conversions, best->conversions);
                   });
  is_certain_ = (isPossible() && is_certain_) ||
                std::any_of(functions.begin(), functions.end(), areAllCertain);
  function_ = is_clear ? best->function : nullptr;
  rank_ = Rank::user_defined;
  second_ = std::make_shared<const ArgumentConversion>(second);
}

ArgumentConversion ArgumentConversion::toParameter(SgType *parameter,
                                                   const CallArgument &argument,
                                                   SgNode *target) {
  if (isSgTypeEllipse(parameter) != nullptr)
    return toEllipsis();
  ArgumentConversion result = standard(parameter, argument, target);
  // An object of the class or of a derived one isn't converted by a function.
  SgType *type = valueType(argument.type);
  if (result.isPossible() ||
      (isSgClassType(type) != nullptr &&
       (areSimilar(type, result.type_) || derivesFrom(type, result.type_))))
    return result;
  result.useConversionFunction(parameter, argument, target);
  // A reference to what the function returns needs no new object.
  if (!result.isPossible() || !result.isCertain() || !result.bindsDirectly())
    result.useConstructor(parameter, argument, target);
  return result;
}

SgFunctionDeclaration *ArgumentConversion::conversionFunction() const {
  return function_ != nullptr &&
                 function_->get_specialFunctionModifier().isConversion()
             ? function_
             : nullptr;
}

bool ArgumentConversion::bindsDirectly() const {
  return second_ != nullptr ? second_->is_direct_ : is_direct_;
}

bool ArgumentConversion::isBetterThan(const ArgumentConversion &other) const {
  if (binding_ == Binding::unused_object ||
      other.binding_ == Binding::unused_object)
    return false;
  if (rank_ != other.rank_)
    return rank_ > other.rank_;
  if (rank_ == Rank::none || rank_ == Rank::ellipsis)
    return false;
  if (rank_ == Rank::user_defined)
    return function_ != nullptr && function_ == other.function_ &&
           second_->isBetterThan(*other.second_);

  const auto isReference = [](const ArgumentConversion &conversion) {
    return conversion.binding_ == Binding::lvalue_reference ||
           conversion.binding_ == Binding::rvalue_reference;
  };
  if (rank_ == Rank::exact && adds_qualifiers_ != other.adds_qualifiers_)
    return other.adds_qualifiers_;
  if (rank_ == Rank::promotion &&
      is_enumeration_to_underlying_ != other.is_enumeration_to_underlying_)
    return is_enumeration_to_underlying_;
  if (is_pointer_to_bool_ != other.is_pointer_to_bool_)
    return other.is_pointer_to_bool_;
  // A null pointer points to no object that could be closer to one of them, or
  // whose qualifiers matter.
  if (!is_null_pointer_ && isCloser(type_, other.type_))
    return true;
  if (!is_null_pointer_ && isCloser(other.type_, type_))
    return false;

  // Both kinds of references can refer to a function, for which "&" is better,
  // and to a temporary object, for which "&&" is better.
  if (isReference(*this) && isReference(other) && binding_ != other.binding_)
    return binding_ == (isSgFunctionType(type_) != nullptr
                            ? Binding::lvalue_reference
                            : Binding::rvalue_reference);

  // Between similar types, the one with fewer qualifiers is better, and an
  // array with a bound.
  auto *pointer = isSgPointerType(type_);
  auto *other_pointer = isSgPointerType(other.type_);
  const bool are_pointers =
      pointer != nullptr && other_pointer != nullptr && !is_null_pointer_;
  if (are_pointers || (isSgArrayType(type_) != nullptr &&
                       isSgArrayType(other.type_) != nullptr)) {
    SgType *object = are_pointers ? pointer->get_base_type() : type_;
    SgType *other_object =
        are_pointers ? other_pointer->get_base_type() : other.type_;
    const bool is_narrower = isSimilarPointee(object, other_object, true);
    const bool is_wider = isSimilarPointee(other_object, object, true);
    if (is_narrower != is_wider)
      return is_narrower;
    if (!is_narrower)
      return false;
  } else if (!differOnlyInQualifiers(type_, other.type_)) {
    return false;
  }
  return binding_ != Binding::none && other.binding_ != Binding::none &&
         other.qualifiers_.includes(qualifiers_) &&
         !qualifiers_.includes(other.qualifiers_);
}

bool isOneBetter(const ArgumentConversions &first,
                 const ArgumentConversions &second) {
  for (size_t index = 0; index < first.size(); ++index)
    if (first[index].isBetterThan(second[index]))
      return true;
  return false;
}

bool areBetter(const ArgumentConversions &first,
               const ArgumentConversions &second) {
  return isOneBetter(first, second) && !isOneBetter(second, first);
}

std::vector<SgMemberFunctionDeclaration *>
usableConversionFunctions(const CallArgument &object) {
  std::vector<SgMemberFunctionDeclaration *> functions;
  for (const ObjectConversion &conversion :
       objectConversions(object, Members::functions))
    functions.push_back(conversion.function);
  return functions;
}

SgTypePtrList convertedTypes(const CallArgument &argument) {
  if (classDefinition(valueType(argument.type)) == nullptr)
    return {argument.is_lvalue ? SageBuilder::buildReferenceType(
                                     Rose::AST::referencedType(argument.type))
                               : argument.type};
  SgTypePtrList types;
  for (SgMemberFunctionDeclaration *function :
       usableConversionFunctions(argument))
    types.push_back(function->get_type()->get_return_type());
  return types;
}

SgExpression *convertObject(SgExpression *object,
                            SgFunctionDeclaration *conversion) {
  auto *member = SageBuilder::buildMemberFunctionRefExp_nfi(
      isSgMemberFunctionSymbol(
          conversion->search_for_symbol_from_symbol_table()),
      false, false);
  auto *access =
      SageBuilder::buildDotExp_nfi(object, member, member->get_type());
  SgExprListExp *arguments = SageBuilder::buildExprListExp_nfi();
  SgFunctionCallExp *call = SageBuilder::buildFunctionCallExp_nfi(
      access, conversion->get_type()->get_return_type(), arguments);
  call->set_source_syntax(SgFunctionCallExp::e_implicit_conversion);
  const SgExpressionPtrList added = {member, access, arguments, call};
  for (SgExpression *expression : added)
    SageBuilder::initializeSemanticExpressionSourceProvenance(expression);
  return call;
}

SgTypePtrList convertConditionalOperands(SgExpression *&first,
                                         SgExpression *&second,
                                         SgNode *target) {
  const ConditionalConversion conversion =
      conversionToOther(first, second, target);
  const ConditionalConversion other = conversionToOther(second, first, target);
  if (conversion.type != nullptr && other.type != nullptr)
    return {conversion.type, other.type};
  if (conversion.type == nullptr && other.type == nullptr)
    return {};
  if (conversion.function != nullptr)
    first = convertObject(first, conversion.function);
  if (other.function != nullptr)
    second = convertObject(second, other.function);
  return {conversion.type != nullptr ? conversion.type : other.type};
}

SgPointerType *compositePointerType(SgType *first, SgType *second,
                                    SgNode *target) {
  SgPointerType *pointer = decayedPointerType(valueType(first));
  SgPointerType *other = decayedPointerType(valueType(second));
  if (pointer == nullptr || other == nullptr)
    return nullptr;
  auto *member = isSgPointerMemberType(pointer);
  auto *other_member = isSgPointerMemberType(other);
  if ((member == nullptr) != (other_member == nullptr))
    return nullptr;
  SgType *object = pointer->get_base_type();
  SgType *other_object = other->get_base_type();
  SgType *value = Rose::AST::unspelledType(object);
  SgType *other_value = Rose::AST::unspelledType(other_object);
  // A function that throws nothing is one of the other type, too.
  auto *function = isSgFunctionType(value);
  auto *other_function = isSgFunctionType(other_value);
  if (function != nullptr && other_function != nullptr) {
    if (isSimilarFunction(function, other_function))
      object = other_value;
    else if (isSimilarFunction(other_function, function))
      other_object = value;
  }
  if (member != nullptr) {
    // A member of a base class is one of the derived class, too.
    SgType *owner = valueType(member->get_class_type());
    SgType *other_owner = valueType(other_member->get_class_type());
    if (derivesFrom(other_owner, owner))
      owner = other_owner;
    else if (!differOnlyInQualifiers(owner, other_owner) &&
             !derivesFrom(owner, other_owner))
      return nullptr;
    SgType *combined = combinedType(object, other_object).type;
    // A member function has its class in its own type, too.
    if (auto *called = isSgMemberFunctionType(combined)) {
      const SgFunctionType *signature = called->get_semantic_signature();
      combined = SageBuilder::buildMemberFunctionType(
          signature != nullptr ? signature : called, owner,
          called->get_mfunc_specifier());
    }
    return combined != nullptr
               ? SageBuilder::buildPointerMemberType(combined, owner)
               : nullptr;
  }
  if (isSgTypeVoid(value) != nullptr || derivesFrom(other_value, value))
    other_object = value;
  else if (isSgTypeVoid(other_value) != nullptr ||
           derivesFrom(value, other_value))
    object = other_value;
  // C has no common type for pointers to different pointers. An array gets the
  // bound that only one of the types has.
  else if (SageInterface::is_C_language() &&
           !differOnlyInQualifiers(value, other_value)) {
    auto *array = isSgArrayType(value);
    auto *other_array = isSgArrayType(other_value);
    if (array == nullptr || other_array == nullptr ||
        !differOnlyInQualifiers(array->get_base_type(),
                                other_array->get_base_type()))
      return nullptr;
    if (losesBound(array, other_array))
      other_object = value;
    else if (losesBound(other_array, array))
      object = other_value;
    else
      return nullptr;
  } else if ((losesBounds(value, other_value) ||
              losesBounds(other_value, value)) &&
             isBeforeCxx20(target))
    return nullptr;
  const TypeQualifiers qualifiers =
      TypeQualifiers::of(pointer->get_base_type());
  const TypeQualifiers others = TypeQualifiers::of(other->get_base_type());
  SgType *combined = combinedType(object, other_object).type;
  return combined != nullptr
             ? SageBuilder::buildPointerType(SageInterface::addQualifiers(
                   combined, qualifiers.is_const || others.is_const,
                   qualifiers.is_volatile || others.is_volatile))
             : nullptr;
}
