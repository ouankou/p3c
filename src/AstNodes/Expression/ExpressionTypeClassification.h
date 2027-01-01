#ifndef REX_EXPRESSION_TYPE_CLASSIFICATION_H
#define REX_EXPRESSION_TYPE_CLASSIFICATION_H

#include "Cxx_Grammar.h"
#include "ROSE_ASSERT.h"

#include <algorithm>
#include <unordered_set>

namespace Rose {
namespace AST {

// The type that a typedef, decltype, typeof or other name spells.  Null if the
// type is not such a spelling.
inline SgType *spelledType(SgType *type) {
  if (auto *alias = isSgTypedefType(type))
    return alias->get_base_type();
  if (auto *expression = isSgDeclType(type))
    return expression->get_base_type();
  if (auto *expression = isSgTypeOfType(type))
    return expression->get_base_type();
  auto *use = isSgNonrealType(type);
  if (use == nullptr)
    return nullptr;
  if (SgType *alias = use->get_aliased_type())
    return alias;
  auto *declaration = isSgNonrealDecl(use->get_declaration());
  ASSERT_not_null(declaration);
  auto *target = declaration->get_templateDeclaration();
  if (auto *usingDeclaration = isSgUsingDeclarationStatement(target)) {
    target = usingDeclaration->get_declaration();
    ASSERT_not_null(target);
  }
  if (auto *alias = isSgTypedefDeclaration(target))
    return alias->get_base_type();
  if (auto *record = isSgClassDeclaration(target))
    return record->get_type();
  if (auto *enumeration = isSgEnumDeclaration(target))
    return enumeration->get_type();
  return nullptr;
}

// The decltype-specifier that a link of a dependent name consists of, as in
// `decltype(f(x))::type`.  Null if the link has a name.
inline SgDeclType *decltypeSpecifier(const SgNonrealDecl *link) {
  return link->get_name().is_null() && link->get_type() != nullptr
             ? isSgDeclType(link->get_type()->get_aliased_type())
             : nullptr;
}

// The decltype that a type is written as, directly or through typedefs.  Null
// if there is none.
inline SgDeclType *writtenDecltype(SgType *type) {
  while (true) {
    ASSERT_not_null(type);
    if (auto *modifier = isSgModifierType(type)) {
      type = modifier->get_base_type();
    } else if (auto *alias = isSgTypedefType(type)) {
      // SgTypedefType::get_base_type() looks through a decltype.
      auto *declaration = isSgTypedefDeclaration(alias->get_declaration());
      ASSERT_not_null(declaration);
      type = declaration->get_base_type();
    } else {
      return isSgDeclType(type);
    }
  }
}

// The type itself, without qualifiers and without the names that spell it.
inline SgType *unspelledType(SgType *type) {
  std::unordered_set<SgType *> visited;
  while (true) {
    ASSERT_not_null(type);
    SgType *next = isSgModifierType(type)
                       ? isSgModifierType(type)->get_base_type()
                       : spelledType(type);
    if (next == nullptr)
      return type;
    ROSE_ASSERT(visited.insert(type).second);
    type = next;
  }
}

// Whether a modifier only has qualifiers.  The one of a vector has its size,
// and the type isn't the same without it.
inline bool isQualifier(const SgTypeModifier &modifier) {
  return !modifier.isIdentity() && !modifier.isVectorType();
}

// The type without its qualifiers.  It stays a vector, for example.
inline SgType *unqualifiedType(SgType *type) {
  SgType *result = type;
  while (type != nullptr) {
    auto *modified = isSgModifierType(type);
    if (modified != nullptr && !isQualifier(modified->get_typeModifier()))
      break;
    type = modified != nullptr ? modified->get_base_type() : spelledType(type);
    if (modified != nullptr)
      result = type;
  }
  return result;
}

// All qualifiers of the type in one modifier.  They can come from several
// places, as in `volatile name` for `typedef const int name`.
inline SgTypeModifier qualifiersOf(SgType *type) {
  SgTypeModifier result;
  while (type != nullptr) {
    auto *modified = isSgModifierType(type);
    if (modified == nullptr) {
      type = spelledType(type);
      continue;
    }
    const SgTypeModifier &modifier = modified->get_typeModifier();
    if (!isQualifier(modifier))
      break;
    if (modifier.get_constVolatileModifier().isConst())
      result.get_constVolatileModifier().setConst();
    if (modifier.get_constVolatileModifier().isVolatile())
      result.get_constVolatileModifier().setVolatile();
    if (modifier.isRestrict())
      result.setRestrict();
    if (modifier.isAtomic())
      result.setAtomic();
    if (modifier.haveAddressSpace())
      result.setAddressSpace(modifier.get_address_space(),
                             modifier.get_address_space_value());
    type = modified->get_base_type();
  }
  return result;
}

// Whether the type itself, or a name that spells it, has such a modifier.
template <typename Predicate>
bool hasTypeModifier(SgType *type, Predicate matches) {
  while (type != nullptr) {
    auto *modified = isSgModifierType(type);
    if (modified != nullptr && matches(modified->get_typeModifier()))
      return true;
    type = modified != nullptr ? modified->get_base_type() : spelledType(type);
  }
  return false;
}

// Whether the values of the type are vectors.  Its other properties are those
// of the elements.
inline bool isVectorType(SgType *type) {
  return hasTypeModifier(type, [](const SgTypeModifier &modifier) {
    return modifier.isVectorType() || modifier.isExtendedVectorType();
  });
}

// The type without qualifiers and names.  It stays a vector.
inline SgType *unqualifiedValueType(SgType *type) {
  return isVectorType(type) ? unqualifiedType(type) : unspelledType(type);
}

// What a reference type refers to.  Any other type is returned as it is.
inline SgType *referencedType(SgType *type) {
  while (true) {
    SgType *reference = unspelledType(type);
    if (auto *lvalue = isSgReferenceType(reference))
      type = lvalue->get_base_type();
    else if (auto *rvalue = isSgRvalueReferenceType(reference))
      type = rvalue->get_base_type();
    else
      return type;
  }
}

inline bool isDependentType(SgType *type);

// Whether the value depends on a parameter of a template
inline bool isDependentValue(SgExpression *expression) {
  if (isSgTemplateParameterVal(expression) != nullptr ||
      isSgNonrealRefExp(expression) != nullptr)
    return true;
  SgType *named = nullptr;
  if (auto *size = isSgSizeOfOp(expression))
    named = size->get_operand_type();
  else if (auto *alignment = isSgAlignOfOp(expression))
    named = alignment->get_operand_type();
  else if (auto *cast = isSgCastExp(expression))
    named = cast->get_type();
  if (named != nullptr && isDependentType(named))
    return true;
  for (SgNode *child : expression->get_traversalSuccessorContainer())
    if (auto *operand = isSgExpression(child))
      if (isDependentValue(operand))
        return true;
  return false;
}

// An argument that is a value has a type, too.
inline bool isDependentArgument(SgTemplateArgument *argument) {
  return (argument->get_type() != nullptr &&
          isDependentType(argument->get_type())) ||
         (argument->get_expression() != nullptr &&
          isDependentValue(argument->get_expression()));
}

// Whether a type is a parameter of a template or depends on one
inline bool isDependentType(SgType *type) {
  type = referencedType(type);
  for (SgType *part = type; part != nullptr;) {
    auto *modified = isSgModifierType(part);
    if (modified != nullptr &&
        modified->get_vector_size_expression() != nullptr)
      return true;
    part = modified != nullptr ? modified->get_base_type() : spelledType(part);
  }
  type = unspelledType(type);
  // An `auto` type is only unknown if it depends on a template.
  if (isSgTemplateType(type) != nullptr || isSgNonrealType(type) != nullptr ||
      isSgTypeDependent(type) != nullptr || isSgAutoType(type) != nullptr)
    return true;
  if (auto *bits = isSgTypeBitInt(type))
    return bits->get_width_expression() != nullptr;
  if (auto *transform = isSgUnaryTransformType(type))
    return isDependentType(transform->get_operand_type());
  if (auto *member = isSgPointerMemberType(type))
    if (isDependentType(member->get_class_type()))
      return true;
  if (auto *pointer = isSgPointerType(type))
    return isDependentType(pointer->get_base_type());
  if (auto *array = isSgArrayType(type))
    return isDependentType(array->get_base_type()) ||
           (array->get_index() != nullptr &&
            isDependentValue(array->get_index()));
  if (auto *function = isSgFunctionType(type)) {
    for (SgType *parameter : function->get_arguments())
      if (isDependentType(parameter))
        return true;
    return isDependentType(function->get_return_type()) ||
           function->get_exception_specification_kind() ==
               SgFunctionType::e_exception_noexcept_dependent;
  }
  auto *class_type = isSgClassType(type);
  if (class_type == nullptr)
    return false;
  if (isSgTemplateClassDeclaration(class_type->get_declaration()) != nullptr)
    return true;
  auto *instance = isSgTemplateInstantiationDecl(class_type->get_declaration());
  if (instance == nullptr)
    return false;
  const SgTemplateArgumentPtrList &arguments =
      instance->get_semanticTemplateArguments();
  return std::any_of(arguments.begin(), arguments.end(), isDependentArgument);
}

// The type that a pointer to a function points to when an operand of this type
// decays, or null if the operand is no function.  A typedef keeps naming the
// function; the prototype that a declaration writes belongs to it alone.
inline SgType *decayedFunctionType(SgType *type) {
  SgType *operand = referencedType(type);
  while (auto *modified = isSgModifierType(operand))
    operand = modified->get_base_type();
  auto *function = isSgFunctionType(unspelledType(operand));
  if (function == nullptr)
    return nullptr;
  if (isSgTypedefType(operand))
    return operand;
  return function->has_source_prototype() ? function->get_semantic_signature()
                                          : function;
}

// What a call of a value of this type calls: `f()`, `(*f)()` and `(**f)()` call
// the same function.
inline SgType *calledType(SgType *type) {
  type = unspelledType(referencedType(type));
  while (auto *pointer = isSgPointerType(type))
    type = unspelledType(pointer->get_base_type());
  return type;
}

// Can a value of this type be called, at least in an instance of the template
// that the call belongs to?
inline bool isCallable(SgType *type) {
  type = calledType(type);
  switch (type->variantT()) {
  case V_SgAutoType:
  case V_SgClassType:
  case V_SgDeclType:
  case V_SgFunctionType:
  case V_SgMemberFunctionType:
  case V_SgNonrealType:
  case V_SgTemplateType:
  case V_SgTypeDependent:
  case V_SgTypeOfType:
    return true;
  default:
    return false;
  }
}

inline SgClassType *resolvedClassType(SgType *type,
                                      bool strip_indirection = false) {
  while (true) {
    type = unspelledType(type);
    if (auto *record = isSgClassType(type))
      return record;
    SgType *base = strip_indirection ? type->findBaseType() : type;
    if (base == type)
      return nullptr;
    type = base;
  }
}

inline SgClassType *
selectedDestructorClass(SgMemberFunctionDeclaration *destructor) {
  if (destructor == nullptr || !SgNode::isLiveNode(destructor) ||
      !destructor->get_specialFunctionModifier().isDestructor() ||
      destructor->get_functionModifier().isDeleted())
    return nullptr;
  const auto selection =
      destructor->get_functionModifier().getDestructorProperties();
  if (selection != SgFunctionModifier::e_destructor_selected_trivial &&
      selection != SgFunctionModifier::e_destructor_selected_nontrivial)
    return nullptr;
  auto *signature = isSgMemberFunctionType(destructor->get_type());
  auto *owner = signature != nullptr
                    ? isSgClassType(signature->get_class_type())
                    : nullptr;
  auto *declaration = owner != nullptr
                          ? isSgClassDeclaration(owner->get_declaration())
                          : nullptr;
  auto *canonical = declaration != nullptr
                        ? declaration->get_firstNondefiningDeclaration()
                        : nullptr;
  auto *scope = isSgClassDefinition(destructor->get_scope());
  if (owner == nullptr ||
      isSgTypeVoid(signature->get_return_type()) == nullptr ||
      !signature->get_arguments().empty() ||
      signature->get_mfunc_specifier() != 0 || scope == nullptr ||
      scope->get_declaration() == nullptr || canonical == nullptr ||
      scope->get_declaration()->get_firstNondefiningDeclaration() != canonical)
    return nullptr;
  return owner;
}

inline bool
namedTypeScopeHasCrossTranslationUnitIdentity(SgScopeStatement *scope) {
  std::unordered_set<SgScopeStatement *> visited;
  while (true) {
    ROSE_ASSERT(scope != nullptr);
    ROSE_ASSERT(visited.insert(scope).second);
    if (isSgGlobal(scope) != nullptr)
      return true;
    if (auto *definition = isSgNamespaceDefinitionStatement(scope)) {
      auto *declaration = definition->get_namespaceDeclaration();
      ASSERT_not_null(declaration);
      if (declaration->get_isUnnamedNamespace())
        return false;
      ROSE_ASSERT(!declaration->get_name().is_null());
      scope = declaration->get_scope();
    } else if (auto *definition = isSgClassDefinition(scope)) {
      auto *declaration = definition->get_declaration();
      ASSERT_not_null(declaration);
      if (declaration->get_isUnNamed())
        return false;
      ROSE_ASSERT(!declaration->get_name().is_null());
      scope = declaration->get_scope();
    } else {
      return false;
    }
  }
}

inline bool temporaryStorageMatchesOwner(
    SgExpression::temporary_storage_duration_enum storage, VariantT scope,
    bool static_storage, bool thread_storage) {
  if (thread_storage)
    return storage == SgExpression::e_temporary_storage_thread;
  if (static_storage || scope == V_SgGlobal ||
      scope == V_SgNamespaceDefinitionStatement)
    return storage == SgExpression::e_temporary_storage_static;
  switch (scope) {
  case V_SgBasicBlock:
  case V_SgFunctionDefinition:
  case V_SgIfStmt:
  case V_SgSwitchStatement:
  case V_SgWhileStmt:
  case V_SgDoWhileStmt:
  case V_SgForStatement:
  case V_SgRangeBasedForStatement:
  case V_SgCatchOptionStmt:
    return storage == SgExpression::e_temporary_storage_automatic;
  default:
    return false;
  }
}

inline bool expressionHasSemanticValueType(VariantT kind,
                                           bool unevaluated_string) {
  switch (kind) {
  case V_SgStringVal:
    return !unevaluated_string;
  case V_SgExprListExp:
  case V_SgCudaKernelExecConfig:
  case V_SgRangeExp:
  case V_SgSubscriptExpression:
  case V_SgDesignator:
  case V_SgAsmOp:
  case V_SgSimpleRequirement:
  case V_SgTypeRequirement:
  case V_SgCompoundRequirement:
  case V_SgRequirementSubstitutionFailure:
  case V_SgNestedRequirement:
  case V_SgTypeExpression:
  case V_SgNullExpression:
  case V_SgOmpNameExpression:
  case V_SgOmpSourceExpression:
  case V_SgOmpInductionItem:
  case V_SgOmpApplyTransformation:
  case V_SgOmpInitModifier:
  case V_SgOmpInitModifierList:
  case V_SgOmpAppendArgsOperation:
  case V_SgOmpMapDistDataPolicy:
  case V_SgOmpMapItem:
    return false;
  default:
    return true;
  }
}

} // namespace AST
} // namespace Rose

#endif
