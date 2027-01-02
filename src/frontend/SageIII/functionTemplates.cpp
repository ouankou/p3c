#include "functionTemplates.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <limits>
#include <map>
#include <utility>

using Rose::AST::isDependentType;
using Rose::AST::isVectorType;
using Rose::AST::referencedType;
using Rose::AST::unqualifiedValueType;
using Rose::AST::unspelledType;

namespace {

// Whether the type is written as "decltype(x)" or "typeof(x)". C++ deduces
// nothing from it.
bool isTypeOfExpression(SgType *type) {
  while (type != nullptr) {
    if (isSgDeclType(type) != nullptr || isSgTypeOfType(type) != nullptr)
      return true;
    auto *modified = isSgModifierType(type);
    type = modified != nullptr ? modified->get_base_type()
                               : Rose::AST::spelledType(type);
  }
  return false;
}

// Null for other types. The name of a parameter stands for its type.
SgTemplateType *parameterType(SgType *type) {
  if (isTypeOfExpression(type) || isVectorType(type))
    return nullptr;
  auto *parameter = isSgTemplateType(unspelledType(type));
  return parameter != nullptr && parameter->get_tpl_args().empty() ? parameter
                                                                   : nullptr;
}

SgName nameOf(const SgTemplateParameter *parameter) {
  if (const SgInitializedName *value = parameter->get_initializedName())
    return value->get_name();
  return isSgTemplateType(parameter->get_type())->get_name();
}

// The dependent name that the type is written as, or null
SgNonrealDecl *dependentName(SgType *type) {
  while (type != nullptr) {
    if (auto *nonreal = isSgNonrealType(type))
      return isSgNonrealDecl(nonreal->get_declaration());
    auto *modified = isSgModifierType(type);
    type = modified != nullptr ? modified->get_base_type()
                               : Rose::AST::spelledType(type);
  }
  return nullptr;
}

// Whether the type is an instance of a class template such as "Box<T, N>",
// also if the template itself is a parameter
bool isInstanceOfClassTemplate(SgType *type) {
  type = unspelledType(type);
  if (auto *object = isSgClassType(type))
    return isSgTemplateClassDeclaration(object->get_declaration()) != nullptr;
  SgNonrealDecl *declaration = dependentName(type);
  if (declaration == nullptr)
    return false;
  // A template that is a member of a dependent class can also be an alias.
  return declaration->get_nonreal_template_role() ==
             SgNonrealDecl::e_nonreal_template_id &&
         isSgNonrealDecl(declaration->get_parent()->get_parent()) == nullptr;
}

// Whether only the instance knows what the dependent type is, as for "typename
// T::type". The arguments of a call determine nothing in it. p3c doesn't
// compare vectors either.
bool canBeReference(SgType *type) {
  if (isTypeOfExpression(type) || isVectorType(type))
    return true;
  type = unspelledType(type);
  switch (type->variantT()) {
  case V_SgClassType:
  case V_SgPointerType:
  case V_SgPointerMemberType:
  case V_SgArrayType:
  case V_SgFunctionType:
  case V_SgMemberFunctionType:
  case V_SgTypeBitInt:
    return false;
  default:
    return parameterType(type) == nullptr && !isInstanceOfClassTemplate(type);
  }
}

// C++ deduces only from the parameter itself, but the best instance can be one
// that doesn't exist.
bool mentions(SgExpression *expression, const SgTemplateParameter *parameter) {
  if (auto *value = isSgTemplateParameterVal(expression))
    return value->get_template_parameter() == nullptr ||
           nameOf(value->get_template_parameter()) == nameOf(parameter);
  const std::vector<SgNode *> children =
      expression->get_traversalSuccessorContainer();
  return std::any_of(
      children.begin(), children.end(), [parameter](SgNode *child) {
        auto *operand = isSgExpression(child);
        return operand != nullptr && mentions(operand, parameter);
      });
}

// Whether the type of an argument for the pattern determines the template
// argument
bool determines(SgType *pattern, const SgTemplateParameter *parameter) {
  pattern = referencedType(pattern);
  if (!isDependentType(pattern))
    return false;
  if (isVectorType(pattern))
    return true;
  if (canBeReference(pattern))
    return false;
  if (auto *bits = isSgTypeBitInt(unspelledType(pattern)))
    return mentions(bits->get_width_expression(), parameter);
  if (SgTemplateType *type = parameterType(pattern)) {
    auto *own = isSgTemplateType(parameter->get_type());
    return own != nullptr &&
           own->get_template_parameter_depth() ==
               type->get_template_parameter_depth() &&
           own->get_template_parameter_position() ==
               type->get_template_parameter_position();
  }
  if (isInstanceOfClassTemplate(pattern)) {
    SgNonrealDecl *instance = dependentName(pattern);
    // The class template can name itself. The template can also be the
    // parameter.
    if (instance == nullptr || instance->get_name() == nameOf(parameter))
      return true;
    const SgTemplateArgumentPtrList &arguments = instance->get_tpl_args();
    return std::any_of(
        arguments.begin(), arguments.end(),
        [parameter](SgTemplateArgument *argument) {
          return argument->get_expression() != nullptr
                     ? mentions(argument->get_expression(), parameter)
                     : determines(argument->get_type(), parameter);
        });
  }
  pattern = unspelledType(pattern);
  if (auto *member = isSgPointerMemberType(pattern))
    if (determines(member->get_class_type(), parameter))
      return true;
  if (auto *pointer = isSgPointerType(pattern))
    return determines(pointer->get_base_type(), parameter);
  if (auto *array = isSgArrayType(pattern))
    return determines(array->get_base_type(), parameter) ||
           (array->get_index() != nullptr &&
            mentions(array->get_index(), parameter));
  auto *function = isSgFunctionType(pattern);
  ROSE_ASSERT(function != nullptr);
  const SgTypePtrList &types = function->get_arguments();
  return determines(function->get_return_type(), parameter) ||
         (function->get_exception_specification_kind() ==
              SgFunctionType::e_exception_noexcept_dependent &&
          mentions(function->get_exception_specification_expression(),
                   parameter)) ||
         std::any_of(types.begin(), types.end(), [parameter](SgType *type) {
           return determines(type, parameter);
         });
}

SgType *withQualifiers(SgType *type, const TypeQualifiers &qualifiers) {
  return qualifiers.is_const || qualifiers.is_volatile
             ? SageInterface::addQualifiers(type, qualifiers.is_const,
                                            qualifiers.is_volatile)
             : type;
}

SgPointerType *decayedPointerType(SgType *type) {
  if (auto *array = isSgArrayType(type))
    return SageBuilder::buildPointerType(array->get_base_type());
  if (isSgFunctionType(type) != nullptr)
    return SageBuilder::buildPointerType(type);
  return isSgPointerType(type);
}

class Deduction {
public:
  // Returns false if the parameter can't have the type of the argument.
  bool deduce(SgType *parameter, const CallArgument &argument) {
    SgType *type = referencedType(argument.type);
    SgType *object = referencedType(parameter);
    if (canBeReference(object))
      return true;
    if (!isReference(parameter)) {
      type = unqualifiedValueType(type);
      if (SgPointerType *pointer = decayedPointerType(type))
        type = pointer;
    } else if (isForLvalue(parameter, argument)) {
      type = SageBuilder::buildReferenceType(type);
    }
    return match(object, type);
  }

  // For a parameter that no argument determines
  void useDefault(SgTemplateType *parameter, SgType *type) {
    const std::pair position(parameter->get_template_parameter_depth(),
                             parameter->get_template_parameter_position());
    if (types_.count(position) == 0)
      if (SgType *known = substitute(type))
        types_.emplace(position, known);
  }

  // The type that the instance returns. Null if it isn't clear.
  SgType *resultOf(SgType *type) const {
    if (!isReference(type))
      return substitute(type);
    SgType *object = substitute(referencedType(type));
    if (object == nullptr)
      return nullptr;
    // A reference to a reference that isn't "&&" twice is one to an lvalue.
    if (isSgReferenceType(unspelledType(type)) != nullptr ||
        isSgReferenceType(object) != nullptr)
      return SageBuilder::buildReferenceType(referencedType(object));
    return SageBuilder::buildRvalueReferenceType(referencedType(object));
  }

  // The type of the parameter in the instance
  SgType *typeOf(SgType *parameter, const CallArgument &argument) const {
    SgType *object = referencedType(parameter);
    SgType *type = referencedType(argument.type);
    const bool is_rvalue_reference =
        isSgRvalueReferenceType(unspelledType(parameter)) != nullptr;
    if (isForLvalue(parameter, argument))
      return SageBuilder::buildReferenceType(type);
    SgType *known = substitute(object);
    if (known == nullptr && canBeReference(object)) {
      // Qualifiers of the parameter don't belong to such a reference.
      if (argument.is_lvalue)
        return SageBuilder::buildReferenceType(type);
      if (is_rvalue_reference || !isReference(parameter))
        return SageBuilder::buildRvalueReferenceType(type);
      return SageBuilder::buildReferenceType(
          SageInterface::addQualifiers(type, true, false));
    }
    if (!isReference(parameter)) {
      if (known != nullptr)
        return known;
      type = unqualifiedValueType(type);
      SgPointerType *pointer = decayedPointerType(type);
      return pointer != nullptr ? pointer : type;
    }
    if (known == nullptr)
      known = withQualifiers(type, TypeQualifiers::of(object));
    if (is_rvalue_reference)
      return SageBuilder::buildRvalueReferenceType(known);
    return SageBuilder::buildReferenceType(known);
  }

private:
  static bool isReference(SgType *parameter) {
    SgType *type = unspelledType(parameter);
    return isSgReferenceType(type) != nullptr ||
           isSgRvalueReferenceType(type) != nullptr;
  }

  // "T &&" is a reference to an lvalue if the argument is one.
  static bool isForLvalue(SgType *parameter, const CallArgument &argument) {
    auto *reference = isSgRvalueReferenceType(unspelledType(parameter));
    if (reference == nullptr || !argument.is_lvalue)
      return false;
    SgType *type = reference->get_base_type();
    const TypeQualifiers qualifiers = TypeQualifiers::of(type);
    return parameterType(type) != nullptr && !qualifiers.is_const &&
           !qualifiers.is_volatile;
  }

  // Returns false if the template argument would need two types.
  bool bind(SgTemplateType *parameter, SgType *type) {
    const auto [found, is_new] = types_.emplace(
        std::make_pair(parameter->get_template_parameter_depth(),
                       parameter->get_template_parameter_position()),
        type);
    return is_new || SageInterface::isEquivalentType(found->second, type);
  }

  // Returns false if no template arguments give the pattern the type. The
  // pattern can have more qualifiers.
  bool match(SgType *pattern, SgType *type) {
    if (isDependentType(pattern) && canBeReference(pattern))
      return true;
    const TypeQualifiers wanted = TypeQualifiers::of(pattern);
    const TypeQualifiers present = TypeQualifiers::of(type);
    if (SgTemplateType *parameter = parameterType(pattern)) {
      SgType *value = unqualifiedValueType(type);
      if (isReference(value))
        return bind(parameter, value);
      return bind(
          parameter,
          withQualifiers(value, {present.is_const && !wanted.is_const,
                                 present.is_volatile && !wanted.is_volatile}));
    }
    if (isInstanceOfClassTemplate(pattern))
      return wanted.includes(present) && matchClass(pattern, type);
    pattern = unqualifiedValueType(pattern);
    type = unqualifiedValueType(type);
    if (!isDependentType(pattern))
      return SageInterface::differOnlyInQualifiers(pattern, type);
    if (auto *bits = isSgTypeBitInt(pattern)) {
      auto *other = isSgTypeBitInt(type);
      return other != nullptr &&
             other->get_is_unsigned() == bits->get_is_unsigned();
    }
    if (auto *member = isSgPointerMemberType(pattern)) {
      auto *other = isSgPointerMemberType(type);
      return other != nullptr &&
             match(member->get_class_type(), other->get_class_type()) &&
             match(member->get_base_type(), other->get_base_type());
    }
    if (auto *pointer = isSgPointerType(pattern)) {
      auto *other = isSgPointerType(type);
      return other != nullptr && isSgPointerMemberType(type) == nullptr &&
             match(pointer->get_base_type(), other->get_base_type());
    }
    if (auto *array = isSgArrayType(pattern)) {
      auto *other = isSgArrayType(type);
      return other != nullptr &&
             match(array->get_base_type(), other->get_base_type());
    }
    if (auto *function = isSgFunctionType(pattern)) {
      auto *other = isSgFunctionType(type);
      return other != nullptr && matchFunction(function, other);
    }
    ROSE_ABORT();
  }

  bool matchFunction(SgFunctionType *pattern, SgFunctionType *type) {
    const SgTypePtrList &parameters = pattern->get_arguments();
    const SgTypePtrList &types = type->get_arguments();
    // One of the parameters can be a pack.
    if (parameters.size() != types.size())
      return true;
    for (size_t index = 0; index < types.size(); ++index)
      if (!match(parameters[index], types[index]))
        return false;
    return match(pattern->get_return_type(), type->get_return_type());
  }

  // The class can also have an instance of the template as a base class.
  bool matchClass(SgType *pattern, SgType *type) {
    auto *object = isSgClassType(unspelledType(type));
    if (object == nullptr)
      return false;
    std::vector<SgType *> found;
    if (!findInstances(object, templateOf(pattern), found))
      return true;
    if (found.size() != 1)
      return !found.empty();
    classes_[pattern] = found.front();
    return matchArguments(dependentName(pattern),
                          isSgTemplateInstantiationDecl(
                              isSgClassType(found.front())->get_declaration()));
  }

  // The instance has further arguments for defaults. After a pack, the
  // positions don't tell which arguments belong together.
  bool matchArguments(SgNonrealDecl *pattern,
                      SgTemplateInstantiationDecl *instance) {
    if (pattern == nullptr)
      return true;
    const SgTemplateArgumentPtrList &patterns = pattern->get_tpl_args();
    const SgTemplateArgumentPtrList &arguments =
        instance->get_semanticTemplateArguments();
    for (size_t index = 0; index < patterns.size() && index < arguments.size();
         ++index) {
      if (patterns[index]->get_is_pack_element())
        return true;
      if (patterns[index]->get_argumentType() ==
              SgTemplateArgument::type_argument &&
          arguments[index]->get_argumentType() ==
              SgTemplateArgument::type_argument &&
          !match(patterns[index]->get_type(), arguments[index]->get_type()))
        return false;
    }
    return true;
  }

  // Null if the template itself is a parameter
  static SgTemplateClassDeclaration *templateOf(SgType *pattern) {
    if (auto *record = isSgClassType(unspelledType(pattern)))
      return isSgTemplateClassDeclaration(record->get_declaration());
    return isSgTemplateClassDeclaration(
        dependentName(pattern)->get_templateDeclaration());
  }

  // Finds all instances if the template is null. Returns false if a class isn't
  // known.
  static bool findInstances(SgClassType *type,
                            SgTemplateClassDeclaration *class_template,
                            std::vector<SgType *> &found) {
    auto *instance = isSgTemplateInstantiationDecl(type->get_declaration());
    if (instance != nullptr &&
        (class_template == nullptr ||
         primaryTemplate(instance->get_templateDeclaration()) ==
             primaryTemplate(class_template))) {
      found.push_back(type);
      return true;
    }
    auto *declaration = isSgClassDeclaration(
        type->get_declaration()->get_definingDeclaration());
    if (declaration == nullptr)
      return false;
    for (SgBaseClass *base :
         declaration->get_definition()->get_inheritances()) {
      SgClassDeclaration *base_class = base->get_base_class();
      if (base_class == nullptr ||
          !findInstances(isSgClassType(base_class->get_type()), class_template,
                         found))
        return false;
    }
    return true;
  }

  bool isArgumentFor(SgTemplateArgument *pattern,
                     SgTemplateArgument *argument) const {
    if (pattern->get_is_pack_element())
      return false;
    if (pattern->get_argumentType() != SgTemplateArgument::type_argument ||
        argument->get_argumentType() != SgTemplateArgument::type_argument)
      return isSameArgument(pattern, argument);
    SgType *type = substitute(pattern->get_type());
    return type != nullptr &&
           SageInterface::isEquivalentType(type, argument->get_type());
  }

  // Null if Sage doesn't know the instance, or if the pattern leaves out
  // arguments
  SgType *instanceOf(SgNonrealDecl *pattern) const {
    auto *class_template =
        pattern != nullptr
            ? isSgTemplateClassDeclaration(pattern->get_templateDeclaration())
            : nullptr;
    if (class_template == nullptr)
      return nullptr;
    const SgTemplateArgumentPtrList &patterns = pattern->get_tpl_args();
    for (SgClassSymbol *symbol : instancesOf(class_template)) {
      const SgTemplateArgumentPtrList &arguments =
          isSgTemplateInstantiationDecl(symbol->get_declaration())
              ->get_semanticTemplateArguments();
      if (std::equal(
              patterns.begin(), patterns.end(), arguments.begin(),
              arguments.end(),
              [this](SgTemplateArgument *wanted, SgTemplateArgument *argument) {
                return isArgumentFor(wanted, argument);
              }))
        return symbol->get_type();
    }
    return nullptr;
  }

  // Null if the type isn't clear
  SgType *substitute(SgType *pattern) const {
    if (!isDependentType(pattern))
      return pattern;
    const TypeQualifiers qualifiers = TypeQualifiers::of(pattern);
    SgType *result = nullptr;
    if (SgTemplateType *parameter = parameterType(pattern)) {
      const auto found =
          types_.find({parameter->get_template_parameter_depth(),
                       parameter->get_template_parameter_position()});
      if (found != types_.end())
        result = found->second;
    } else if (const auto found = classes_.find(pattern);
               found != classes_.end()) {
      result = found->second;
    } else if (isInstanceOfClassTemplate(pattern)) {
      result = instanceOf(dependentName(pattern));
    } else if (auto *pointer = isSgPointerType(unspelledType(pattern))) {
      if (isSgPointerMemberType(pointer) == nullptr)
        if (SgType *type = substitute(pointer->get_base_type()))
          result = SageBuilder::buildPointerType(type);
    }
    return result == nullptr || isReference(result)
               ? result
               : withQualifiers(result, qualifiers);
  }

  // By depth and position
  std::map<std::pair<int, int>, SgType *> types_;
  // The classes that the instances of class templates in the parameters are
  std::map<SgType *, SgType *> classes_;
};

struct TemplateParameters {
  // The ones that the arguments of a call must determine
  SgTemplateParameterPtrList required;
  std::vector<std::pair<SgTemplateType *, SgType *>> defaults;

  TemplateParameters(SgFunctionDeclaration *function,
                     const DirectiveNames &names) {
    const SgTemplateParameterPtrList &parameters =
        *SageBuilder::getTemplateParameterList(function);
    for (size_t index = 0; index < parameters.size(); ++index) {
      if (parameters[index]->get_is_parameter_pack())
        continue;
      if (!names.hasDefaultTemplateArgument(function, index))
        required.push_back(parameters[index]);
      else if (SgType *type = names.defaultTemplateType(function, index))
        defaults.emplace_back(isSgTemplateType(parameters[index]->get_type()),
                              type);
    }
  }
};

// There is one parameter for each argument, and perhaps further ones with
// default arguments. A pack stands for the parameters from its position on.
std::optional<CallSignature>
signatureOfBestInstance(const SgTypePtrList &parameters, size_t pack,
                        SgType *result,
                        const TemplateParameters &template_parameters,
                        const CallArguments &arguments) {
  Deduction deduction;
  for (const SgTemplateParameter *parameter : template_parameters.required)
    if (std::none_of(
            parameters.begin(), parameters.begin() + arguments.size(),
            [parameter](SgType *type) { return determines(type, parameter); }))
      return std::nullopt;
  for (size_t index = 0; index < std::min(pack, arguments.size()); ++index)
    if (isDependentType(parameters[index]) &&
        !deduction.deduce(parameters[index], arguments[index]))
      return std::nullopt;
  for (const auto &[parameter, type] : template_parameters.defaults)
    deduction.useDefault(parameter, type);
  SgTypePtrList types;
  for (size_t index = 0; index < arguments.size(); ++index) {
    SgType *parameter = parameters[index];
    if (!isDependentType(parameter)) {
      types.push_back(parameter);
      continue;
    }
    // Each element of a pack has its own type.
    Deduction element = deduction;
    if (index >= pack && !element.deduce(parameter, arguments[index]))
      return std::nullopt;
    types.push_back(element.typeOf(parameter, arguments[index]));
  }
  return CallSignature{types, deduction.resultOf(result)};
}

} // namespace

bool isFunctionTemplate(SgFunctionDeclaration *function) {
  const SgTemplateParameterPtrList *parameters =
      SageBuilder::getTemplateParameterList(function);
  return parameters != nullptr && !parameters->empty();
}

std::optional<CallSignature>
signatureForArguments(SgFunctionDeclaration *function,
                      const CallArguments &arguments,
                      const DirectiveNames &names, SgScopeStatement *block) {
  const bool is_template = isFunctionTemplate(function);
  const SgTypePtrList &types = function->get_type()->get_arguments();
  const SgInitializedNamePtrList &declared = function->get_args();
  ROSE_ASSERT(types.size() == declared.size());
  const bool has_ellipsis =
      !types.empty() && isSgTypeEllipse(types.back()) != nullptr;
  const size_t count = types.size() - (has_ellipsis ? 1 : 0);
  SgTypePtrList parameters;
  size_t pack = std::numeric_limits<size_t>::max();
  for (size_t index = 0; index < count; ++index) {
    const bool is_pack = declared[index]->get_is_parameter_pack();
    if (is_pack && index + 1 == count) {
      pack = parameters.size();
      parameters.resize(std::max(pack, arguments.size()), types[index]);
      continue;
    }
    // Without written template arguments, such a pack is empty.
    if (is_pack && is_template)
      continue;
    if (parameters.size() >= arguments.size() &&
        !names.hasDefaultArgument(function, index, block))
      return std::nullopt;
    parameters.push_back(types[index]);
  }
  if (parameters.size() < arguments.size() && !has_ellipsis)
    return std::nullopt;
  SgType *result = function->get_type()->get_return_type();
  if (is_template) {
    const size_t named = std::min(arguments.size(), parameters.size());
    std::optional<CallSignature> instance = signatureOfBestInstance(
        parameters, pack, result, TemplateParameters(function, names),
        CallArguments(arguments.begin(), arguments.begin() + named));
    if (!instance)
      return std::nullopt;
    parameters = std::move(instance->parameters);
    result = instance->result;
    if (result == nullptr)
      result = SgTypeDependent::createType();
  }
  parameters.resize(arguments.size(), has_ellipsis ? types.back() : nullptr);
  return CallSignature{parameters, result};
}

bool canConvertTo(SgFunctionDeclaration *conversion, SgType *type) {
  SgType *result = conversion->get_type()->get_return_type();
  return !isDependentType(result) ||
         Deduction().deduce(referencedType(result),
                            CallArgument(referencedType(type)));
}
