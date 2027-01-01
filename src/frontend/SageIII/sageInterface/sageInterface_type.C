#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sage3basic.h"

#include "integerWidth.h"
#include "sageInterface.h"

#include <iostream>
#include <array>

#include <memory>

#include <cstdint>
#include <limits>

#include <unordered_set>
#include <vector>

using namespace std;


// originally from src/midend/astInlining/typeTraits.C
// src/midend/astUtil/astInterface/AstInterface.C
namespace SageInterface {

namespace {
SgType *resolveNonrealType(SgNonrealType *type) {
  ROSE_ASSERT(type != nullptr);
  SgNonrealDecl *source = isSgNonrealDecl(type->get_declaration());
  ROSE_ASSERT(source != nullptr);
  SgDeclarationStatement *target = source->get_templateDeclaration();
  if (target == nullptr || isSgTemplateClassDeclaration(target) ||
      isSgTemplateTypedefDeclaration(target)) {
    return nullptr;
  }
  SgType *resolved = nullptr;
  if (SgClassDeclaration *decl = isSgClassDeclaration(target)) {
    resolved = decl->get_type();
  } else if (SgTypedefDeclaration *decl = isSgTypedefDeclaration(target)) {
    resolved = decl->get_type();
  } else if (SgEnumDeclaration *decl = isSgEnumDeclaration(target)) {
    resolved = decl->get_type();
  } else {
    return nullptr;
  }
  ROSE_ASSERT(resolved != nullptr && resolved != type);
  return resolved;
}

std::array<const SgDeclarationStatementPtrList *, 2>
classMemberDeclarationLists(SgClassDefinition *definition) {
  ROSE_ASSERT(definition != nullptr);
  auto *auxiliary = definition->get_auxiliary_declarations();
  if (auxiliary != nullptr) {
    ROSE_ASSERT(auxiliary->get_parent() == definition);
    auxiliary->validate_semantic_non_output_role();
  }
  return {&definition->get_members(),
          auxiliary != nullptr ? &auxiliary->get_declarations() : nullptr};
}

// Does the class lack some of its members?  A class that is part of a template
// has no implicit ones, and an instance of a template has only those that the
// program uses.
bool lacksMembers(SgClassDefinition *definition) {
  return SageInterface::getEnclosingNode<SgTemplateClassDefinition>(
             definition, /*includingSelf=*/true) != nullptr ||
         SageInterface::getEnclosingNode<SgTemplateInstantiationDefn>(
             definition, /*includingSelf=*/true) != nullptr ||
         SageInterface::getEnclosingNode<SgTemplateFunctionDefinition>(
             definition) != nullptr;
}

} // namespace

std::string getTypeName(SgType *type) {
  std::string typeName;

  switch (type->variantT()) {
  case V_SgTypeComplex:
    typeName = "complex";
    break;
  case V_SgTypeImaginary:
    typeName = "imaginary";
    break;
  case V_SgTypeBool:
    typeName = "bool";
    break;
  case V_SgTypeChar:
    typeName = "char";
    break;
  case V_SgTypeVoid:
    typeName = "void";
    break;
  case V_SgTypeInt:
    typeName = "int";
    break;
  case V_SgTypeDouble:
    typeName = "double";
    break;
  case V_SgTypeFloat:
    typeName = "float";
    break;
  case V_SgTypeLong:
    typeName = "long";
    break;
  case V_SgTypeLongDouble:
    typeName = "long double";
    break;
  case V_SgTypeEllipse:
    typeName = "ellipse";
    break;
  case V_SgTypeGlobalVoid:
    typeName = "void";
    break;
  case V_SgTypeLongLong:
    typeName = "long long";
    break;
  case V_SgTypeShort:
    typeName = "short";
    break;
  case V_SgTypeSignedChar:
    typeName = "signed char";
    break;
  case V_SgTypeSignedInt:
    typeName = "signed int";
    break;
  case V_SgTypeSignedLong:
    typeName = "signed long";
    break;
  case V_SgTypeSignedShort:
    typeName = "signed short";
    break;
  case V_SgTypeUnknown:
    typeName = "unknown";
    break;
  case V_SgTypeDependent:
    typeName = "dependent";
    break;
  case V_SgTypeUnsignedChar:
    typeName = "unsigned char";
    break;
  case V_SgTypeUnsignedInt:
    typeName = "unsigned int";
    break;
  case V_SgTypeUnsignedLong:
    typeName = "unsigned long";
    break;
  case V_SgTypeUnsignedShort:
    typeName = "unsigned short";
    break;
  case V_SgTypeUnsignedLongLong:
    typeName = "unsigned long long";
    break;
  case V_SgReferenceType: {
    ROSE_ASSERT(isSgReferenceType(type)->get_base_type() != NULL);
    typeName = getTypeName(isSgReferenceType(type)->get_base_type()) + "&";
    break;
  }
  case V_SgPointerType: {
    ROSE_ASSERT(isSgPointerType(type)->get_base_type() != NULL);
    typeName = getTypeName(isSgPointerType(type)->get_base_type()) + "*";
    break;
  }
  case V_SgModifierType: {
    ROSE_ASSERT(isSgModifierType(type)->get_base_type() != NULL);
    SgModifierType *modifier = isSgModifierType(type);
    typeName = modifier->unparseToString();
    break;
  }
  case V_SgEnumType:
  case V_SgNamedType: {
    SgNamedType *sageNamedType = isSgNamedType(type);
    ROSE_ASSERT(sageNamedType != NULL);
    typeName = sageNamedType->get_name().str();
    break;
  }
  case V_SgClassType: {
    SgClassType *sageClassType = isSgClassType(type);
    ROSE_ASSERT(sageClassType != NULL);
    typeName = sageClassType->get_name().str();
    break;
  }
  case V_SgTypedefType: {
    SgTypedefType *sageTypedefType = isSgTypedefType(type);
    ROSE_ASSERT(sageTypedefType != NULL);
    typeName = sageTypedefType->get_name().str();
    break;
  }
  case V_SgPointerMemberType: {
    SgPointerMemberType *pointerMemberType = isSgPointerMemberType(type);
    ROSE_ASSERT(pointerMemberType != NULL);
    SgClassType *classType = isSgClassType(
        pointerMemberType->get_class_type()->stripTypedefsAndModifiers());
    ROSE_ASSERT(classType != NULL);
    SgClassDeclaration *classDeclaration =
        isSgClassDeclaration(classType->get_declaration());
    ROSE_ASSERT(classDeclaration != NULL);
    typeName = classDeclaration->get_name().str();
    break;
  }
  case V_SgArrayType: {
    ROSE_ASSERT(isSgArrayType(type)->get_base_type() != NULL);
    typeName = getTypeName(isSgArrayType(type)->get_base_type());
    break;
  }
  case V_SgFunctionType: {
    SgFunctionType *functionType = isSgFunctionType(type);
    ROSE_ASSERT(functionType != NULL);
    typeName = functionType->get_mangled().str();
    break;
  }
  case V_SgMemberFunctionType: {
    SgMemberFunctionType *memberFunctionType = isSgMemberFunctionType(type);
    ROSE_ASSERT(memberFunctionType != NULL);
    SgClassType *classType = isSgClassType(
        memberFunctionType->get_class_type()->stripTypedefsAndModifiers());
    ROSE_ASSERT(classType != NULL);
    SgClassDeclaration *classDeclaration =
        isSgClassDeclaration(classType->get_declaration());
    ROSE_ASSERT(classDeclaration != NULL);
    typeName = classDeclaration->get_name().str();
    break;
  }
  case V_SgTypeWchar:
    typeName = "wchar";
    break;
  case V_SgTypeChar8:
    typeName = "char8_t";
    break;
  case V_SgTypeChar16:
    typeName = "char16_t";
    break;
  case V_SgTypeChar32:
    typeName = "char32_t";
    break;
  case V_SgTypeDefault:
    typeName = "default";
    break;
  case V_SgTypeBitInt: {
    auto *bitInt = isSgTypeBitInt(type);
    typeName = bitInt->get_is_unsigned() ? "unsigned _BitInt(" : "_BitInt(";
    typeName += bitInt->get_width_expression() != nullptr
                    ? bitInt->get_width_expression()->unparseToString()
                    : std::to_string(bitInt->get_width());
    typeName += ")";
    break;
  }
  case V_SgTypeTargetBuiltin: {
    SgTypeTargetBuiltin *targetBuiltin = isSgTypeTargetBuiltin(type);
    ROSE_ASSERT(targetBuiltin != nullptr);
    ROSE_ASSERT(!targetBuiltin->get_spelling().is_null());
    typeName = targetBuiltin->get_spelling().getString();
    break;
  }
  default: {
    printf("default reached in switch within SageInterface::getTypeName "
           "type->sage_class_name() = %s variant = %d \n",
           type->sage_class_name(), type->variant());
    ROSE_ABORT();
    break;
  }
  }

  return typeName;
}

namespace {
struct ActiveTypeCheck {
  const SgType *type;
  const ActiveTypeCheck *previous;

  ActiveTypeCheck(const SgType *type, const ActiveTypeCheck *previous)
      : type(type), previous(previous) {
    for (auto *ancestor = previous; ancestor != nullptr;
         ancestor = ancestor->previous) {
      if (ancestor->type != type)
        continue;
      fprintf(stderr,
              "REX_AST_INVARIANT[unknown-type-cycle]: type=%p has a cyclic "
              "dependency\n",
              static_cast<const void *>(type));
      ROSE_ABORT();
    }
  }
};

bool containsUnknownTypeImpl(const SgType *type,
                             const ActiveTypeCheck *active) {
  if (type == NULL)
    return true;

  if (isSgTypeUnknown(type) || isSgTypeDefault(type))
    return true;

  ActiveTypeCheck check(type, active);
  auto contains = [&](const SgType *component) {
    return containsUnknownTypeImpl(component, &check);
  };

  if (auto *mod = isSgModifierType(type))
    return contains(mod->get_base_type());
  if (auto *memPtr = isSgPointerMemberType(type))
    return contains(memPtr->get_base_type()) ||
           contains(memPtr->get_class_type());
  if (auto *ptr = isSgPointerType(type))
    return contains(ptr->get_base_type());
  if (auto *ref = isSgReferenceType(type))
    return contains(ref->get_base_type());
  if (auto *rref = isSgRvalueReferenceType(type))
    return contains(rref->get_base_type());
  if (auto *arr = isSgArrayType(type))
    return contains(arr->get_base_type());
  if (auto *complex = isSgTypeComplex(type))
    return contains(complex->get_base_type());
  if (auto *imaginary = isSgTypeImaginary(type))
    return contains(imaginary->get_base_type());
  if (auto *td = isSgTypedefType(type))
    return contains(td->get_base_type());
  if (auto *transform = isSgUnaryTransformType(type))
    return contains(transform->get_operand_type());
  if (auto *typeOf = isSgTypeOfType(type))
    return contains(typeOf->get_base_type());
  if (auto *tmpl = isSgTemplateType(type)) {
    for (const SgTemplateArgument *arg : tmpl->get_tpl_args()) {
      if (arg == nullptr ||
          arg->get_argumentType() != SgTemplateArgument::type_argument ||
          contains(arg->get_type()))
        return true;
    }
  }
  if (auto *func = isSgFunctionType(type)) {
    if (auto *member = isSgMemberFunctionType(func);
        member != nullptr && member->get_class_type() != nullptr &&
        contains(member->get_class_type()))
      return true;
    if (contains(func->get_return_type()))
      return true;
    const SgFunctionParameterTypeList *params = func->get_argument_list();
    if (params == NULL)
      return true;
    const SgTypePtrList &args = params->get_arguments();
    for (const SgType *arg : args) {
      if (contains(arg))
        return true;
    }
    return false;
  }
  if (auto *declType = isSgDeclType(type))
    return contains(declType->get_base_type());

  return false;
}
} // namespace

bool containsUnknownType(const SgType *type) {
  return containsUnknownTypeImpl(type, nullptr);
}

// by Jeremiah
// Return bool for C++ code, and int for C code
SgType *getBoolType(SgNode *n) {
  bool isC =
      SageInterface::getEnclosingSourceFile(n, false)->get_outputLanguage() ==
      SgFile::e_C_language;
  if (isC) {
    return SgTypeInt::createType();
  } else {
    return SgTypeBool::createType();
  }
}

//! Check if a type is an integral type, only allowing signed/unsigned short,
//! int, long, long long.
////!
////! There is another similar function named SgType::isIntegerType(), which
/// allows additional types char, wchar, and bool.
bool isStrictIntegerType(SgType *t) {
  ROSE_ASSERT(t != NULL);
  t = t->stripType(SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_DECLTYPE_TYPE);

  switch (t->variant()) {
  case T_SHORT:
  case T_SIGNED_SHORT:
  case T_UNSIGNED_SHORT:
  case T_INT:
  case T_SIGNED_INT:
  case T_UNSIGNED_INT:
  case T_LONG:
  case T_SIGNED_LONG:
  case T_UNSIGNED_LONG:
  case T_LONG_LONG:
  case T_SIGNED_LONG_LONG:
  case T_UNSIGNED_LONG_LONG:
    return true;
  default:
    return false;
  }
}

bool isScalarType(SgType *t) {
  ROSE_ASSERT(t);
  t = t->stripTypedefsAndModifiers();
  if (isSgFloatingPointType(t) || isSgIntegralType(t))
    return true;
  switch (t->variantT()) {
  case V_SgTypeVoid:
  case V_SgTypeComplex:
  case V_SgTypeImaginary:
    return true;
  default:
    return false;
  }
}

bool isStructType(SgType *t) {
  bool result = false;
  ROSE_ASSERT(t != NULL);
  SgClassType *class_type = isSgClassType(t);
  if (class_type) {
    SgDeclarationStatement *decl = class_type->get_declaration();
    result = isStructDeclaration(decl);
  }
  return result;
}

bool isUnionType(SgType *t) {
  bool result = false;
  ROSE_ASSERT(t != NULL);
  SgClassType *class_type = isSgClassType(t);
  if (class_type) {
    SgDeclarationStatement *decl = class_type->get_declaration();
    result = isUnionDeclaration(decl);
  }
  return result;
}

SgType *getBaseFromType(SgType *t) {

  SgType *deref = t->dereference();
  if (deref && deref != t)
    return getBaseFromType(deref);
  return t;
}

// Is this a const type?
bool isConstType(SgType *t) {
  return Rose::AST::hasTypeModifier(t, [](SgTypeModifier &modifier) {
    return modifier.get_constVolatileModifier().isConst();
  });
}

bool differOnlyInQualifiers(SgType *first, SgType *second) {
  first = Rose::AST::unqualifiedValueType(first);
  second = Rose::AST::unqualifiedValueType(second);
  auto *first_array = isSgArrayType(first);
  auto *second_array = isSgArrayType(second);
  if (first_array == nullptr || second_array == nullptr)
    return isEquivalentType(first, second);
  return templateExpressionEquivalence(first_array->get_index(),
                                       second_array->get_index()) &&
         differOnlyInQualifiers(first_array->get_base_type(),
                                second_array->get_base_type());
}

SgType *addQualifiers(SgType *t, bool is_const, bool is_volatile) {
  if (auto *array = isSgArrayType(t)) {
    SgType *element = array->get_base_type();
    SgType *qualified = addQualifiers(element, is_const, is_volatile);
    if (qualified == element)
      return t;
    SgExpression *bound = array->get_index();
    return SageBuilder::buildArrayType(
        qualified, bound != nullptr ? copyExpression(bound) : nullptr);
  }

  is_const = is_const && !isConstType(t);
  is_volatile = is_volatile && !isVolatileType(t);
  if (!is_const && !is_volatile)
    return t;
  SgTypeModifier modifier;
  // The qualifiers of a type share one modifier.
  if (auto *qualified = isSgModifierType(t)) {
    SgTypeModifier others = qualified->get_typeModifier();
    others.get_constVolatileModifier().unsetConst();
    others.get_constVolatileModifier().unsetVolatile();
    others.unsetRestrict();
    if (others == SgTypeModifier()) {
      modifier = qualified->get_typeModifier();
      t = qualified->get_base_type();
    }
  }
  if (is_const)
    modifier.get_constVolatileModifier().setConst();
  if (is_volatile)
    modifier.get_constVolatileModifier().setVolatile();
  return SageBuilder::buildModifierType(t, modifier);
}

bool convertsToCondition(SgType *t) {
  auto *object =
      isSgClassType(Rose::AST::unspelledType(Rose::AST::referencedType(t)));
  auto *declaration =
      object != nullptr
          ? isSgClassDeclaration(
                object->get_declaration()->get_definingDeclaration())
          : nullptr;
  if (declaration == nullptr)
    return false;
  SgClassDefinition *definition = declaration->get_definition();
  for (const auto *members : classMemberDeclarationLists(definition)) {
    if (members == nullptr)
      continue;
    for (SgDeclarationStatement *member : *members) {
      auto *function = isSgMemberFunctionDeclaration(member);
      if (function == nullptr ||
          !function->get_specialFunctionModifier().isConversion())
        continue;
      SgType *result = Rose::AST::unspelledType(
          Rose::AST::referencedType(function->get_type()->get_return_type()));
      // An explicit function is called only if its result is a bool. An array
      // and a function are pointers in a condition.
      if (isSgTypeBool(result) != nullptr ||
          (!function->get_functionModifier().isExplicit() &&
           (isScalarType(result) || isSgPointerType(result) != nullptr ||
            isSgPointerMemberType(result) != nullptr ||
            isSgEnumType(result) != nullptr ||
            isSgArrayType(result) != nullptr ||
            isSgFunctionType(result) != nullptr)))
        return true;
    }
  }
  for (SgBaseClass *base : definition->get_inheritances())
    if (base->get_base_class() != nullptr &&
        convertsToCondition(base->get_base_class()->get_type()))
      return true;
  return false;
}

SgType *addConst(SgType *t) { return addQualifiers(t, true, false); }

// Remove a top-level const from the type, if present
SgType *removeConst(SgType *t) {
  if (SgType *spelled = Rose::AST::spelledType(t))
    return removeConst(spelled);
  if (isSgModifierType(t)) {
    SgModifierType *newT = deepCopy(isSgModifierType(t));
    ROSE_ASSERT(newT);
    SgTypeModifier &modifier = newT->get_typeModifier();
    SgConstVolatileModifier &cv = modifier.get_constVolatileModifier();
    cv.unsetConst();
    return newT;
  }
  return t;
}

// Is this a volatile type?
bool isVolatileType(SgType *t) {
  return Rose::AST::hasTypeModifier(t, [](SgTypeModifier &modifier) {
    return modifier.get_constVolatileModifier().isVolatile();
  });
}

// Is this a restrict type?
bool isRestrictType(SgType *t) {
  return Rose::AST::hasTypeModifier(
      t, [](SgTypeModifier &modifier) { return modifier.isRestrict(); });
}

// Is this type a non-constant reference type?
bool isNonconstReference(SgType *t) {
  auto *reference =
      t != nullptr ? isSgReferenceType(Rose::AST::unspelledType(t)) : nullptr;
  return reference != nullptr && !isConstType(reference->get_base_type());
}

// Is this type a constant or non-constant reference type?
bool isReferenceType(SgType *t) {
  return t != nullptr && isSgReferenceType(Rose::AST::unspelledType(t));
}

// Is this type a pointer type?
bool isPointerType(SgType *t) {
  return t != nullptr && isSgPointerType(Rose::AST::unspelledType(t));
}

bool isPointerToNonConstType(SgType *type) {
  auto *pointer = type != nullptr
                      ? isSgPointerType(Rose::AST::unspelledType(type))
                      : nullptr;
  return pointer != nullptr && !isConstType(pointer->get_base_type());
}

//! Check if an expression is an array access (SgPntrArrRefExp) . If so, return
//! its name and subscripts if requested.
bool isArrayReference(SgExpression *ref, SgExpression **arrayName /*=NULL*/,
                      vector<SgExpression *> **subscripts /*=NULL*/) {
  SgExpression *arrayRef = NULL;
  if (ref->variantT() == V_SgPntrArrRefExp) {
    if (subscripts != 0 || arrayName != 0) {
      SgExpression *n = ref;
      while (true) {
        SgPntrArrRefExp *arr = isSgPntrArrRefExp(n);
        if (arr == 0)
          break;
        n = arr->get_lhs_operand();
        // store left hand for possible reference exp to array variable
        if (arrayName != 0)
          arrayRef = n;
        // right hand stores subscripts
        if (subscripts != 0) // must insert to be the first here !! The last
                             // visited rhs will be the first dimension!!
          (*subscripts)->insert((*subscripts)->begin(), arr->get_rhs_operand());
      } // end while
      if (arrayName != NULL) {
        *arrayName = arrayRef;
      }
    }
    return true;
  }
  return false;
}

//! Calculate the number of elements of an array type
size_t getArrayElementCount(SgArrayType *t) {
  ROSE_ASSERT(t);
  SgExpression *indexExp = t->get_index();
  ROSE_ASSERT(indexExp != nullptr && isSgNullExpression(indexExp) == nullptr);
  SgUnsignedLongVal *valExp = isSgUnsignedLongVal(indexExp);
  SgIntVal *valExpInt = isSgIntVal(indexExp);
  SgUnsignedLongLongIntVal *valExpLongLong =
      isSgUnsignedLongLongIntVal(indexExp);
  ROSE_ASSERT(valExp || valExpInt || valExpLongLong);
  size_t result;
  if (valExpInt != nullptr) {
    ROSE_ASSERT(valExpInt->get_value() >= 0);
    result = static_cast<size_t>(valExpInt->get_value());
  } else if (valExp != nullptr) {
    ROSE_ASSERT(Detail::unsignedValueFitsIn<size_t>(valExp->get_value()));
    result = static_cast<size_t>(valExp->get_value());
  } else {
    ROSE_ASSERT(
        Detail::unsignedValueFitsIn<size_t>(valExpLongLong->get_value()));
    result = static_cast<size_t>(valExpLongLong->get_value());
  }

  SgArrayType *arraybase =
      isSgArrayType(t->get_base_type()->stripTypedefsAndModifiers());
  if (arraybase) {
    const size_t innerCount = getArrayElementCount(arraybase);
    ROSE_ASSERT(innerCount == 0 ||
                result <= std::numeric_limits<size_t>::max() / innerCount);
    result *= innerCount;
  }

  return result;
}

SgType *getArrayElementType(SgType *t) {
  ROSE_ASSERT(t);
  SgType *current_type =
      t->stripType(SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_TYPEDEF_TYPE |
                   SgType::STRIP_REFERENCE_TYPE);
  while (auto *array_type = isSgArrayType(current_type))
    current_type = array_type->get_base_type()->stripTypedefsAndModifiers();
  return current_type;
}

SgType *getElementType(SgType *t) {
  ROSE_ASSERT(t);
  t = Rose::AST::unspelledType(Rose::AST::referencedType(t));
  VariantT vt = t->variantT();
  if (vt == V_SgPointerType)
    return static_cast<SgPointerType *>(t)->get_base_type();
  else if (vt == V_SgArrayType)
    return static_cast<SgArrayType *>(t)->get_base_type();
  else
    return NULL;
}

//! Get the number of dimensions of an array type
int getDimensionCount(SgType *mytype) {
  ROSE_ASSERT(mytype != NULL);
  int dimension = 0;
  SgType *current_type = mytype->stripType(SgType::STRIP_MODIFIER_TYPE |
                                           SgType::STRIP_TYPEDEF_TYPE |
                                           SgType::STRIP_REFERENCE_TYPE);
  while (auto *array_type = isSgArrayType(current_type)) {
    dimension++;
    current_type = array_type->get_base_type()->stripTypedefsAndModifiers();
  }
  return dimension;
}

// The type that decltype(x) or typeof(x) means.  Null if only an instance of
// the template around it has one.
static SgType *typeOfOperand(SgType *type) {
  SgType *result = Rose::AST::spelledType(type);
  return result != nullptr && !Rose::AST::isDependentType(result) ? result
                                                                  : nullptr;
}

bool isDefaultConstructible(SgType *type) {
  ROSE_ASSERT(type != nullptr);
  switch (type->variantT()) {
  case V_SgArrayType:
    return isDefaultConstructible(isSgArrayType(type)->get_base_type());

  case V_SgModifierType:
    return isDefaultConstructible(isSgModifierType(type)->get_base_type());

  case V_SgDeclType:
  case V_SgTypeOfType: {
    SgType *result = typeOfOperand(type);
    return result != nullptr && isDefaultConstructible(result);
  }

  case V_SgClassType: {
    SgClassDeclaration *decl =
        isSgClassDeclaration(isSgClassType(type)->get_declaration());
    ROSE_ASSERT(decl != nullptr);
    decl = isSgClassDeclaration(decl->get_definingDeclaration());
    ROSE_ASSERT(decl != nullptr);
    SgClassDefinition *defn = decl->get_definition();
    ROSE_ASSERT(defn != nullptr);
    auto *source = getEnclosingSourceFile(defn);
    if (source != nullptr &&
        source->get_inputLanguage() == SgFile::e_C_language)
      return true;
    bool hasAnyConstructor = false;
    for (const auto *declarations : classMemberDeclarationLists(defn)) {
      if (declarations == nullptr)
        continue;
      for (auto *declaration : *declarations) {
        auto *fundecl = isSgMemberFunctionDeclaration(declaration);
        if (fundecl == nullptr ||
            !fundecl->get_specialFunctionModifier().isConstructor())
          continue;
        hasAnyConstructor = true;
        const auto &properties = fundecl->get_functionModifier();
        if (properties.isDefaultConstructor() && !properties.isDeleted() &&
            !properties.isIneligibleSpecialMember() &&
            fundecl->get_declarationModifier().get_accessModifier().isPublic())
          return true;
      }
    }
    ROSE_ASSERT(hasAnyConstructor || lacksMembers(defn));
    return false;
  }

  case V_SgTypedefType:
    return isDefaultConstructible(isSgTypedefType(type)->get_base_type());

  case V_SgNonrealType: {
    if (SgType *resolved = resolveNonrealType(isSgNonrealType(type))) {
      return isDefaultConstructible(resolved);
    }
    return false;
  }

  case V_SgTemplateType:
  case V_SgAutoType:
    return false;

  case V_SgReferenceType:
  case V_SgRvalueReferenceType:
    return false;

  case V_SgTypeSigned128bitInteger:
  case V_SgTypeUnsigned128bitInteger:
  case V_SgTypeBitInt:
  case V_SgTypeTargetBuiltin:

  case V_SgTypeComplex:
  case V_SgTypeImaginary:
  case V_SgEnumType:
  case V_SgPointerType:
  case V_SgPointerMemberType:
  case V_SgTypeBool:
  case V_SgTypeChar:
  case V_SgTypeDouble:
  case V_SgTypeFloat:
  case V_SgTypeInt:
  case V_SgTypeLong:
  case V_SgTypeLongDouble:
  case V_SgTypeLongLong:
  case V_SgTypeNullptr:
  case V_SgTypeShort:
  case V_SgTypeSignedChar:
  case V_SgTypeSignedInt:
  case V_SgTypeSignedLong:
  case V_SgTypeSignedShort:
  case V_SgTypeUnsignedChar:
  case V_SgTypeUnsignedInt:
  case V_SgTypeUnsignedLong:
  case V_SgTypeUnsignedLongLong:
  case V_SgTypeUnsignedShort:
  case V_SgTypeWchar:

  case V_SgTypeChar8:
  case V_SgTypeChar16:
  case V_SgTypeChar32:

    return true;

  case V_SgTypeVoid:
  case V_SgTypeGlobalVoid:
    return false;

  default:
    std::cerr << "REX_AST_INVARIANT[default-constructible-type]: unexpected "
              << type->class_name() << std::endl;
    ROSE_ABORT();
  }
}

bool isCopyConstructible(SgType *type) {
  ROSE_ASSERT(type != nullptr);
  switch (type->variantT()) {
  case V_SgArrayType:
    return false;

  case V_SgModifierType:
    return isCopyConstructible(isSgModifierType(type)->get_base_type());

  case V_SgFunctionType:
  case V_SgMemberFunctionType:
  case V_SgTypeEllipse:
    return false;

  case V_SgDeclType:
  case V_SgTypeOfType: {
    SgType *result = typeOfOperand(type);
    return result != nullptr && isCopyConstructible(result);
  }

  case V_SgClassType: {
    SgClassDeclaration *decl =
        isSgClassDeclaration(isSgClassType(type)->get_declaration());
    ROSE_ASSERT(decl != nullptr);
    SgClassDeclaration *definingDecl =
        isSgClassDeclaration(decl->get_definingDeclaration());
    ROSE_ASSERT(definingDecl != nullptr);
    SgClassDefinition *defn = definingDecl->get_definition();
    ROSE_ASSERT(defn != nullptr);
    auto *source = getEnclosingSourceFile(defn);
    if (source != nullptr &&
        source->get_inputLanguage() == SgFile::e_C_language)
      return true;
    bool hasPublicCopyConstructor = false, hasAnyCopyConstructor = false;
    for (const auto *declarations : classMemberDeclarationLists(defn)) {
      if (declarations == nullptr)
        continue;
      for (auto *declaration : *declarations) {
        const auto *fundecl = isSgFunctionDeclaration(declaration);
        if (fundecl == nullptr)
          continue;
        if (fundecl->get_functionModifier().getCopyMoveKind() ==
            SgFunctionModifier::e_copy_constructor) {
          hasAnyCopyConstructor = true;
          if (fundecl->get_declarationModifier()
                  .get_accessModifier()
                  .isPublic() &&
              !fundecl->get_functionModifier().isDeleted() &&
              !fundecl->get_functionModifier().isIneligibleSpecialMember())
            hasPublicCopyConstructor = true;
        }
        if (fundecl->get_functionModifier().isPureVirtual()) {
          return false;
        }
      }
    }

    ROSE_ASSERT(hasAnyCopyConstructor || lacksMembers(defn));
    return hasPublicCopyConstructor;
  }

  case V_SgTypedefType:
    return isCopyConstructible(isSgTypedefType(type)->get_base_type());

  case V_SgNonrealType: {
    if (SgType *resolved = resolveNonrealType(isSgNonrealType(type))) {
      return isCopyConstructible(resolved);
    }
    return false;
  }

  case V_SgTemplateType:
  case V_SgAutoType:
    return false;

  case V_SgTypeSigned128bitInteger:
  case V_SgTypeUnsigned128bitInteger:
  case V_SgTypeBitInt:
  case V_SgTypeTargetBuiltin:

  case V_SgReferenceType:
  case V_SgRvalueReferenceType:
  case V_SgTypeComplex:
  case V_SgTypeImaginary:
  case V_SgEnumType:
  case V_SgPointerType:
  case V_SgPointerMemberType:
  case V_SgTypeBool:
  case V_SgTypeChar:
  case V_SgTypeDouble:
  case V_SgTypeFloat:
  case V_SgTypeInt:
  case V_SgTypeLong:
  case V_SgTypeLongDouble:
  case V_SgTypeLongLong:
  case V_SgTypeNullptr:
  case V_SgTypeShort:
  case V_SgTypeSignedChar:
  case V_SgTypeSignedInt:
  case V_SgTypeSignedLong:
  case V_SgTypeSignedShort:
  case V_SgTypeUnsignedChar:
  case V_SgTypeUnsignedInt:
  case V_SgTypeUnsignedLong:
  case V_SgTypeUnsignedLongLong:
  case V_SgTypeUnsignedShort:
  case V_SgTypeWchar:

  case V_SgTypeChar8:
  case V_SgTypeChar16:
  case V_SgTypeChar32:

    return true;

  case V_SgTypeVoid:
  case V_SgTypeGlobalVoid:
    return false;

  default:
    std::cerr << "REX_AST_INVARIANT[copy-constructible-type]: unexpected "
              << type->class_name() << std::endl;
    ROSE_ABORT();
  }
}

bool isAssignable(SgType *type) {
  ROSE_ASSERT(type != nullptr);
  switch (type->variantT()) {
  case V_SgArrayType:
    return false;

  case V_SgModifierType:
    if (isSgModifierType(type)
            ->get_typeModifier()
            .get_constVolatileModifier()
            .isConst())
      return false;
    return isAssignable(isSgModifierType(type)->get_base_type());

  case V_SgFunctionType:
  case V_SgMemberFunctionType:
  case V_SgReferenceType:
  case V_SgRvalueReferenceType:
  case V_SgTypeEllipse:
    return false;

  case V_SgDeclType:
  case V_SgTypeOfType: {
    SgType *result = typeOfOperand(type);
    return result != nullptr && isAssignable(result);
  }

  case V_SgClassType: {
    SgClassDeclaration *decl =
        isSgClassDeclaration(isSgClassType(type)->get_declaration());
    ROSE_ASSERT(decl != nullptr);
    SgClassDeclaration *definingDecl =
        isSgClassDeclaration(decl->get_definingDeclaration());
    ROSE_ASSERT(definingDecl != nullptr);
    SgClassDefinition *defn = definingDecl->get_definition();
    ROSE_ASSERT(defn != nullptr);
    auto *source = getEnclosingSourceFile(defn);
    if (source != nullptr &&
        source->get_inputLanguage() == SgFile::e_C_language) {
      for (auto *declaration : defn->get_members()) {
        auto *member = isSgVariableDeclaration(declaration);
        if (member == nullptr)
          continue;
        for (auto *name : member->get_variables()) {
          auto *member_type = name->get_type();
          while (true) {
            if (isConstType(member_type))
              return false;
            member_type = member_type->stripTypedefsAndModifiers();
            auto *array = isSgArrayType(member_type);
            if (array == nullptr)
              break;
            member_type = array->get_base_type();
          }
          if (!isAssignable(member_type))
            return false;
        }
      }
      return true;
    }
    bool hasPublicAssignOperator = false, hasAnyAssignOperator = false;
    for (const auto *declarations : classMemberDeclarationLists(defn)) {
      if (declarations == nullptr)
        continue;
      for (auto *declaration : *declarations) {
        const auto *fundecl = isSgFunctionDeclaration(declaration);
        if (fundecl == nullptr ||
            fundecl->get_functionModifier().getCopyMoveKind() !=
                SgFunctionModifier::e_copy_assignment)
          continue;
        hasAnyAssignOperator = true;
        if (fundecl->get_declarationModifier()
                .get_accessModifier()
                .isPublic() &&
            !fundecl->get_functionModifier().isDeleted() &&
            !fundecl->get_functionModifier().isIneligibleSpecialMember())
          hasPublicAssignOperator = true;
      }
    }
    ROSE_ASSERT(hasAnyAssignOperator || lacksMembers(defn));
    return hasPublicAssignOperator;
  }

  case V_SgTypedefType:
    return isAssignable(isSgTypedefType(type)->get_base_type());

  case V_SgNonrealType: {
    if (SgType *resolved = resolveNonrealType(isSgNonrealType(type))) {
      return isAssignable(resolved);
    }
    return false;
  }

  case V_SgTemplateType:
  case V_SgAutoType:
    return false;

  case V_SgTypeSigned128bitInteger:
  case V_SgTypeUnsigned128bitInteger:
  case V_SgTypeBitInt:
  case V_SgTypeTargetBuiltin:

  case V_SgTypeComplex:
  case V_SgTypeImaginary:
  case V_SgEnumType:
  case V_SgPointerType:
  case V_SgPointerMemberType:
  case V_SgTypeBool:
  case V_SgTypeChar:
  case V_SgTypeDouble:
  case V_SgTypeFloat:
  case V_SgTypeInt:
  case V_SgTypeLong:
  case V_SgTypeLongDouble:
  case V_SgTypeLongLong:
  case V_SgTypeNullptr:
  case V_SgTypeShort:
  case V_SgTypeSignedChar:
  case V_SgTypeSignedInt:
  case V_SgTypeSignedLong:
  case V_SgTypeSignedShort:
  case V_SgTypeUnsignedChar:
  case V_SgTypeUnsignedInt:
  case V_SgTypeUnsignedLong:
  case V_SgTypeUnsignedLongLong:
  case V_SgTypeUnsignedShort:
  case V_SgTypeWchar:

  case V_SgTypeChar8:
  case V_SgTypeChar16:
  case V_SgTypeChar32:

    return true;

  case V_SgTypeVoid:
  case V_SgTypeGlobalVoid:
    return false;

  default:
    std::cerr << "REX_AST_INVARIANT[assignable-type]: unexpected "
              << type->class_name() << std::endl;
    ROSE_ABORT();
  }
}

SgType *getFirstVarType(SgVariableDeclaration *decl) {
  ROSE_ASSERT(decl);
  SgVariableSymbol *sym = getFirstVarSym(decl);
  ROSE_ASSERT(sym);
  return sym->get_type();
}

bool isPureVirtualClass(SgType *type,
                        const ClassHierarchyWrapper &classHierarchy) {
  SgClassType *classType = isSgClassType(type);
  if (classType == NULL)
    return false;

  SgClassDeclaration *classDeclaration =
      isSgClassDeclaration(classType->get_declaration());
  ROSE_ASSERT(classDeclaration != NULL);

  classDeclaration =
      isSgClassDeclaration(classDeclaration->get_definingDeclaration());
  if (classDeclaration == NULL) {
    // There's no defining declaration. We really can't tell
    return false;
  }
  SgClassDefinition *classDefinition = classDeclaration->get_definition();

  // Find all superclasses
  const ClassHierarchyWrapper::ClassDefSet &ancestors =
      classHierarchy.getAncestorClasses(classDefinition);
  set<SgClassDefinition *> inclusiveAncestors(ancestors.begin(),
                                              ancestors.end());
  inclusiveAncestors.insert(classDefinition);

  // Find all virtual and concrete functions
  set<SgMemberFunctionDeclaration *> concreteFunctions, pureVirtualFunctions;
  for (SgClassDefinition *c : inclusiveAncestors) {
    for (SgDeclarationStatement *memberDeclaration : c->get_members()) {
      if (SgMemberFunctionDeclaration *memberFunction =
              isSgMemberFunctionDeclaration(memberDeclaration)) {
        if (memberFunction->get_functionModifier().isPureVirtual()) {
          pureVirtualFunctions.insert(memberFunction);
        } else {
          concreteFunctions.insert(memberFunction);
        }
      }
    }
  }

  // Check if each virtual function is implemented somewhere
  for (SgMemberFunctionDeclaration *virtualFunction : pureVirtualFunctions) {
    bool foundConcrete = false;

    for (SgMemberFunctionDeclaration *concreteFunction : concreteFunctions) {
      if (concreteFunction->get_name() != virtualFunction->get_name())
        continue;

      if (concreteFunction->get_args().size() !=
          virtualFunction->get_args().size())
        continue;

      bool argsMatch = true;
      for (size_t i = 0; i < concreteFunction->get_args().size(); i++) {
        if (concreteFunction->get_args()[i]->get_type() !=
            virtualFunction->get_args()[i]->get_type()) {
          argsMatch = false;
          break;
        }
      }

      if (!argsMatch)
        continue;

      foundConcrete = true;
      break;
    }

    // If there's a pure virtual function with no corresponding concrete
    // function, the type is pure virtual
    if (!foundConcrete) {
      return true;
    }
  }

  return false;
}

namespace {
SgType *typeForTrait(const SgType *input, unsigned char strip) {
  ROSE_ASSERT(input != nullptr);
  SgType *type = input->stripType(strip);
  std::unordered_set<SgType *> visited;
  while (isSgNonrealType(type)) {
    ROSE_ASSERT(visited.insert(type).second);
    SgType *resolved = resolveNonrealType(isSgNonrealType(type));
    ROSE_ASSERT(resolved != nullptr && resolved != type);
    type = resolved->stripType(strip);
  }
  ROSE_ASSERT(type != nullptr && !isSgTypeUnknown(type) &&
              !isSgTypeDefault(type) && !isSgTypeDependent(type) &&
              !isSgTemplateType(type));
  return type;
}

SgClassDefinition *completeClassDefinitionForType(SgType *type) {
  ROSE_ASSERT(type != nullptr);
  SgClassType *sgClassType = isSgClassType(type->stripTypedefsAndModifiers());
  ROSE_ASSERT(sgClassType != nullptr);

  SgClassDeclaration *decl =
      isSgClassDeclaration(sgClassType->get_declaration());
  ROSE_ASSERT(decl && "Requires a complete class type");
  SgClassDeclaration *definingDeclaration =
      isSgClassDeclaration(decl->get_definingDeclaration());
  ROSE_ASSERT(definingDeclaration && "Requires a complete class type");
  SgClassDefinition *classDef = definingDeclaration->get_definition();
  ROSE_ASSERT(classDef && "Requires a complete class type");
  return classDef;
}

struct TypeTraitClassHierarchyCache {
  SgProject *project = nullptr;
  uint64_t modificationSequence = 0;
  std::unique_ptr<ClassHierarchyWrapper> hierarchy;
};

ClassHierarchyWrapper &cachedTypeTraitClassHierarchy(SgClassDefinition *owner) {
  SgProject *project = getProject(owner);
  ROSE_ASSERT(project != nullptr);
  static thread_local TypeTraitClassHierarchyCache cache;
  const uint64_t sequence = SgNode::get_globalAstModificationSequence();
  if (!cache.hierarchy || cache.project != project ||
      cache.modificationSequence != sequence) {
    cache.hierarchy = std::make_unique<ClassHierarchyWrapper>(project);
    cache.project = project;
    cache.modificationSequence = sequence;
  }

  return *cache.hierarchy;
}

enum class ExceptionGuarantee { cannot_throw, can_throw, unevaluated };

ExceptionGuarantee
specialMemberExceptionGuarantee(SgMemberFunctionDeclaration *member) {
  const auto &properties = member->get_functionModifier();
  if (properties.isGnuAttributeNoThrow())
    return ExceptionGuarantee::cannot_throw;
  auto *type = member->get_declared_exception_signature();
  if (type == nullptr) {
    ROSE_ASSERT(member->get_type() != nullptr &&
                member->get_type()->get_exception_specification_kind() ==
                    SgFunctionType::e_exception_none);
    return ExceptionGuarantee::can_throw;
  }
  switch (type->get_exception_specification_kind()) {
  case SgFunctionType::e_exception_dynamic_none:
  case SgFunctionType::e_exception_nothrow:
  case SgFunctionType::e_exception_noexcept:
  case SgFunctionType::e_exception_noexcept_true:
    return ExceptionGuarantee::cannot_throw;
  case SgFunctionType::e_exception_none:
  case SgFunctionType::e_exception_dynamic:
  case SgFunctionType::e_exception_ms_any:
  case SgFunctionType::e_exception_noexcept_false:
    return ExceptionGuarantee::can_throw;
  // The translated program never needed this specification, so the compiler
  // never evaluated it ([except.spec]).
  case SgFunctionType::e_exception_unevaluated:
  case SgFunctionType::e_exception_uninstantiated:
    return ExceptionGuarantee::unevaluated;
  default:
    ROSE_ABORT();
  }
}

bool classSpecialMemberCannotThrow(
    SgType *type, SgFunctionModifier::copy_move_kind_enum kind) {
  auto *definition = completeClassDefinitionForType(type);
  bool found = false, eligible = false;
  SgMemberFunctionDeclaration *unevaluated = nullptr;
  for (const auto *declarations : classMemberDeclarationLists(definition)) {
    if (declarations == nullptr)
      continue;
    for (auto *declaration : *declarations) {
      auto *member = isSgMemberFunctionDeclaration(declaration);
      if (member == nullptr)
        continue;
      const auto &properties = member->get_functionModifier();
      const bool matches =
          kind == SgFunctionModifier::e_copy_move_none
              ? member->get_specialFunctionModifier().isConstructor() &&
                    properties.isDefaultConstructor() &&
                    member->get_args().empty()
              : properties.getCopyMoveKind() == kind;
      if (!matches)
        continue;
      found = true;
      if (properties.isIneligibleSpecialMember())
        continue;
      eligible = true;
      switch (specialMemberExceptionGuarantee(member)) {
      case ExceptionGuarantee::cannot_throw:
        break;
      case ExceptionGuarantee::can_throw:
        return false;
      case ExceptionGuarantee::unevaluated:
        if (unevaluated == nullptr)
          unevaluated = member;
        break;
      }
    }
  }
  ROSE_ASSERT(found || kind == SgFunctionModifier::e_copy_move_none);
  if (unevaluated != nullptr) {
    std::cerr << "REX_AST_INVARIANT[unevaluated-exception-specification]: "
              << unevaluated->get_qualified_name().getString()
              << " has an exception specification the translated program "
                 "never needed, so its nothrow guarantee is unknown"
              << std::endl;
    ROSE_ABORT();
  }
  return eligible;
}
} // namespace

vector<SgMemberFunctionDeclaration *>
GetAllMemberFunctionsInClassHierarchy(SgType *type) {
  auto *classDef = completeClassDefinitionForType(type);
  ClassHierarchyWrapper &classHierarchy =
      cachedTypeTraitClassHierarchy(classDef);
  vector<SgMemberFunctionDeclaration *> allMemberFunctions;
  const ClassHierarchyWrapper::ClassDefSet &ancestors =
      classHierarchy.getAncestorClasses(classDef);
  set<SgClassDefinition *> inclusiveAncestors(ancestors.begin(),
                                              ancestors.end());
  inclusiveAncestors.insert(classDef);

  for (SgClassDefinition *c : inclusiveAncestors) {
    for (SgDeclarationStatement *memberDeclaration : c->get_members()) {
      if (SgMemberFunctionDeclaration *memberFunction =
              isSgMemberFunctionDeclaration(memberDeclaration)) {
        allMemberFunctions.push_back(memberFunction);
      }
    }
  }

  return allMemberFunctions;
}

vector<SgVariableDeclaration *>
GetAllVariableDeclarationsInAncestors(SgType *type) {
  auto *classDef = completeClassDefinitionForType(type);
  ClassHierarchyWrapper &classHierarchy =
      cachedTypeTraitClassHierarchy(classDef);
  vector<SgVariableDeclaration *> allVariableDeclarations;
  const ClassHierarchyWrapper::ClassDefSet &ancestors =
      classHierarchy.getAncestorClasses(classDef);
  set<SgClassDefinition *> exclusiveAncestors(ancestors.begin(),
                                              ancestors.end());

  for (SgClassDefinition *c : exclusiveAncestors) {
    for (SgDeclarationStatement *memberDeclaration : c->get_members()) {
      if (SgVariableDeclaration *sgVariableDeclaration =
              isSgVariableDeclaration(memberDeclaration)) {
        allVariableDeclarations.push_back(sgVariableDeclaration);
      }
    }
  }

  return allVariableDeclarations;
}

bool HasNoThrowAssign(const SgType *const inputType) {
  // Strip typedef and array
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);

  if (isConstType(type))
    return false;

  if (isReferenceType(type))
    return false;

  if (HasTrivialAssign(type))
    return true;

  type = type->stripTypedefsAndModifiers();
  return isSgClassType(type) != nullptr &&
         classSpecialMemberCannotThrow(type,
                                       SgFunctionModifier::e_copy_assignment);
}

bool HasNoThrowCopy(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);

  if (HasTrivialCopy(type))
    return true;

  return isSgClassType(type) != nullptr &&
         classSpecialMemberCannotThrow(type,
                                       SgFunctionModifier::e_copy_constructor);
}

bool HasNoThrowConstructor(const SgType *const inputType) {
  // Strip typedef and array
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);

  if (HasTrivialConstructor(type))
    return true;

  type = type->stripTypedefsAndModifiers();
  return isSgClassType(type) != nullptr &&
         classSpecialMemberCannotThrow(type,
                                       SgFunctionModifier::e_copy_move_none);
}

bool HasTrivialAssign(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);
  if (isConstType(type) || isReferenceType(type) ||
      isSgRvalueReferenceType(type))
    return false;
  type = type->stripTypedefsAndModifiers();
  if (isSgTypeVoid(type))
    return false;
  if (isScalarType(type) || isSgPointerType(type) ||
      isSgPointerMemberType(type) || isSgEnumType(type) ||
      isSgTypeNullptr(type))
    return true;
  if (isSgClassType(type) == nullptr)
    return false;
  auto *definition = completeClassDefinitionForType(type);
  auto *source = getEnclosingSourceFile(definition);
  if (source != nullptr && source->get_inputLanguage() == SgFile::e_C_language)
    return true;
  bool foundCopyAssignment = false, foundEligibleAssignment = false;
  for (const auto *declarations : classMemberDeclarationLists(definition)) {
    if (declarations == nullptr)
      continue;
    for (auto *declaration : *declarations) {
      auto *member = isSgMemberFunctionDeclaration(declaration);
      if (member == nullptr ||
          member->get_functionModifier().getCopyMoveKind() !=
              SgFunctionModifier::e_copy_assignment)
        continue;
      foundCopyAssignment = true;
      if (member->get_functionModifier().isIneligibleSpecialMember())
        continue;
      foundEligibleAssignment = true;
      if (!member->get_functionModifier().isTrivialSpecialMember())
        return false;
    }
  }
  ROSE_ASSERT(foundCopyAssignment);
  return foundEligibleAssignment;
}

bool HasTrivialCopy(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);
  if (isSgTypeVoid(type))
    return false;
  if (isScalarType(type) || isSgPointerType(type) ||
      isSgPointerMemberType(type) || isSgEnumType(type) ||
      isSgTypeNullptr(type) || isSgReferenceType(type) ||
      isSgRvalueReferenceType(type))
    return true;
  if (isSgClassType(type) == nullptr)
    return false;
  auto *definition = completeClassDefinitionForType(type);
  auto *source = getEnclosingSourceFile(definition);
  if (source != nullptr && source->get_inputLanguage() == SgFile::e_C_language)
    return true;
  bool foundCopyConstructor = false, foundEligibleConstructor = false;
  for (const auto *declarations : classMemberDeclarationLists(definition)) {
    if (declarations == nullptr)
      continue;
    for (auto *declaration : *declarations) {
      auto *member = isSgMemberFunctionDeclaration(declaration);
      if (member == nullptr ||
          member->get_functionModifier().getCopyMoveKind() !=
              SgFunctionModifier::e_copy_constructor)
        continue;
      foundCopyConstructor = true;
      if (member->get_functionModifier().isIneligibleSpecialMember())
        continue;
      foundEligibleConstructor = true;
      if (!member->get_functionModifier().isTrivialSpecialMember())
        return false;
    }
  }
  ROSE_ASSERT(foundCopyConstructor);
  return foundEligibleConstructor;
}

bool HasTrivialConstructor(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);
  if (isSgTypeVoid(type) || isSgReferenceType(type) ||
      isSgRvalueReferenceType(type))
    return false;
  if (isScalarType(type) || isSgPointerType(type) ||
      isSgPointerMemberType(type) || isSgEnumType(type) ||
      isSgTypeNullptr(type))
    return true;
  if (isSgClassType(type) == nullptr)
    return false;
  auto *definition = completeClassDefinitionForType(type);
  auto *source = getEnclosingSourceFile(definition);
  if (source != nullptr && source->get_inputLanguage() == SgFile::e_C_language)
    return true;
  bool hasAnyConstructor = false;
  bool foundDefaultConstructor = false;
  for (const auto *declarations : classMemberDeclarationLists(definition)) {
    if (declarations == nullptr)
      continue;
    for (auto *declaration : *declarations) {
      auto *member = isSgMemberFunctionDeclaration(declaration);
      if (member == nullptr ||
          !member->get_specialFunctionModifier().isConstructor())
        continue;
      hasAnyConstructor = true;
      const auto &properties = member->get_functionModifier();
      if (properties.isDefaultConstructor() &&
          !properties.isIneligibleSpecialMember()) {
        foundDefaultConstructor = true;
        if (!properties.isTrivialSpecialMember())
          return false;
      }
    }
  }
  ROSE_ASSERT(hasAnyConstructor);
  return foundDefaultConstructor;
}

bool HasTrivialDestructor(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_MODIFIER_TYPE |
                                             SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);
  if (isSgTypeVoid(type))
    return false;
  if (isScalarType(type) || isPointerType(type) ||
      isSgPointerMemberType(type) || isSgEnumType(type) ||
      isSgTypeNullptr(type) || isSgReferenceType(type) ||
      isSgRvalueReferenceType(type))
    return true;
  if (isSgClassType(type) == nullptr)
    return false;
  auto *definition = completeClassDefinitionForType(type);
  auto *source = getEnclosingSourceFile(definition);
  if (source != nullptr && source->get_inputLanguage() == SgFile::e_C_language)
    return true;
  auto *destructor = getDefaultDestructor(definition->get_declaration());
  ROSE_ASSERT(destructor != nullptr);
  const auto properties =
      destructor->get_functionModifier().getDestructorProperties();
  ROSE_ASSERT(properties == SgFunctionModifier::e_destructor_selected_trivial ||
              properties ==
                  SgFunctionModifier::e_destructor_selected_nontrivial);
  return properties == SgFunctionModifier::e_destructor_selected_trivial;
}

bool HasVirtualDestructor(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE);

  if (!IsClass(type)) {
    return false;
  }

  vector<SgMemberFunctionDeclaration *> allMemberFunctions =
      GetAllMemberFunctionsInClassHierarchy(type);
  for (SgMemberFunctionDeclaration *memberFunction : allMemberFunctions) {
    if (memberFunction->get_functionModifier().isVirtual() &&
        memberFunction->get_specialFunctionModifier().isDestructor())
      return true;
  }

  // No virtual destructor(s) found
  return false;
}

bool IsAbstract(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE);
  if (!IsClass(type)) {
    return false;
  }
  return SageInterface::isPureVirtualClass(
      type,
      cachedTypeTraitClassHierarchy(completeClassDefinitionForType(type)));
}

bool IsBaseOf(const SgType *const inputBaseType,
              const SgType *const inputDerivedType) {
  // Strip typedef and array
  SgType *baseType = typeForTrait(
      inputBaseType, SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_MODIFIER_TYPE);
  SgType *derivedType =
      typeForTrait(inputDerivedType,
                   SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_MODIFIER_TYPE);

  if (!IsClass(baseType) || !IsClass(derivedType)) {
    return false;
  }

  SgClassType *baseClassType = isSgClassType(baseType);
  SgClassDefinition *classDef = completeClassDefinitionForType(derivedType);

  // Find all superclasses
  const ClassHierarchyWrapper::ClassDefSet &ancestors =
      cachedTypeTraitClassHierarchy(classDef).getAncestorClasses(classDef);
  set<SgClassDefinition *> inclusiveAncestors(ancestors.begin(),
                                              ancestors.end());
  inclusiveAncestors.insert(classDef);

  // Match types
  for (SgClassDefinition *c : inclusiveAncestors) {
    if (c->get_declaration()->get_type()->stripType(
            SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_ARRAY_TYPE |
            SgType::STRIP_MODIFIER_TYPE) == baseClassType)
      return true;
  }
  return false;
}

bool IsClass(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE);
  return isSgClassType(type) && (!IsUnion(type));
}

bool IsEmpty(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE);

  if (!IsClass(type))
    return false;

  SgClassDefinition *classDefinition = completeClassDefinitionForType(type);
  SgDeclarationStatementPtrList &members = classDefinition->get_members();
  for (SgDeclarationStatementPtrList::iterator it = members.begin();
       it != members.end(); ++it) {
    SgDeclarationStatement *declarationStatement = *it;
    ROSE_ASSERT(declarationStatement != NULL);

    if (SgMemberFunctionDeclaration *memberFunctionDeclaration =
            isSgMemberFunctionDeclaration(declarationStatement)) {
      // Member function can't be virtual
      if (memberFunctionDeclaration->get_functionModifier().isVirtual())
        return false;
    } else if (SgVariableDeclaration *sgVariableDeclaration =
                   isSgVariableDeclaration(declarationStatement)) {
      if (SageInterface::isStatic(sgVariableDeclaration))
        continue;
      for (SgInitializedName *name : sgVariableDeclaration->get_variables()) {
        ROSE_ASSERT(name != nullptr);
        SgVariableDefinition *definition = name->get_definition();
        ROSE_ASSERT(definition != nullptr);
        if (definition->get_bitfield() != nullptr) {
          if (!definition->get_is_zero_width_bitfield())
            return false;
        } else if (!definition->get_has_no_unique_address() ||
                   !IsEmpty(definition->get_type())) {
          return false;
        }
      }
    }
  }

  // No virtual base classes
  SgBaseClassPtrList &baseClasses = classDefinition->get_inheritances();
  for (SgBaseClassPtrList::iterator it = baseClasses.begin();
       it != baseClasses.end(); ++it) {
    // Base class can't be virtual

    ROSE_ASSERT((*it)->get_baseClassModifier() != NULL);
    if ((*it)->get_baseClassModifier()->isVirtual())
      return false;

    // Base classes must be empty as well
    SgClassDeclaration *baseClass = (*it)->get_base_class();
    ROSE_ASSERT(baseClass != NULL);
    if (!IsEmpty(baseClass->get_type()))
      return false;
  }

  return true;
}

bool IsEnum(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE);
  return isSgEnumType(type);
}

bool IsLiteralType(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE |
                                             SgType::STRIP_MODIFIER_TYPE);

  // Scalars, Pointers and Reference are literal
  if (isScalarType(type) || isReferenceType(type) || isPointerType(type)) {
    return true;
  }

  ROSE_ABORT();
}

bool IsPod(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);
  if (IsTrivial(type) && IsStandardLayout(type))
    return true;
  return false;
}

bool IsPolymorphic(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_MODIFIER_TYPE |
                                             SgType::STRIP_TYPEDEF_TYPE);

  if (!IsClass(type)) {
    return false;
  }

  vector<SgMemberFunctionDeclaration *> allMemberFunctions =
      GetAllMemberFunctionsInClassHierarchy(type);
  for (SgMemberFunctionDeclaration *memberFunction : allMemberFunctions) {
    if (memberFunction->get_functionModifier().isVirtual())
      return true;
  }
  return false;
}

bool IsStandardLayout(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_MODIFIER_TYPE |
                                             SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);

  if (isSgTypeVoid(type))
    return false;

  // isPointerType are scalar
  if (isScalarType(type) || isPointerType(type))
    return true;

  if (isSgClassType(type) == nullptr)
    return false;
  SgClassDefinition *classDef = completeClassDefinitionForType(type);

  // If we have a virtual function, then it not OK
  for (SgDeclarationStatement *memberDeclaration : classDef->get_members()) {
    if (SgMemberFunctionDeclaration *memberFunction =
            isSgMemberFunctionDeclaration(memberDeclaration)) {
      if (memberFunction->get_functionModifier().isVirtual())
        return false;
    }
  }

  // No virtual base classes
  SgBaseClassPtrList &baseClasses = classDef->get_inheritances();
  for (SgBaseClassPtrList::iterator it = baseClasses.begin();
       it != baseClasses.end(); ++it) {
    // Base class can't be virtual
    ROSE_ASSERT((*it)->get_baseClassModifier() != NULL);
    if ((*it)->get_baseClassModifier()->isVirtual())
      return false;
  }

  bool haveNonStaticData = false;
  SgType *firstNonStaticDataMember = NULL;

  // same access control (private, protected, public) for all its non-static
  // data members
  bool first = true;
  SgAccessModifier::access_modifier_enum prevModifier =
      SgAccessModifier::e_unknown;
  for (SgDeclarationStatement *memberDeclaration : classDef->get_members()) {
    // has no non-static data members with brace- or equal- initializers.
    if (SgVariableDeclaration *memberVariable =
            isSgVariableDeclaration(memberDeclaration)) {
      if (memberVariable->get_declarationModifier()
              .get_storageModifier()
              .isStatic())
        continue;

      SgAccessModifier::access_modifier_enum mod =
          memberDeclaration->get_declarationModifier()
              .get_accessModifier()
              .get_modifier();
      if (!first && mod != prevModifier) {
        return false;
      }

      if (first) {
        first = false;
        firstNonStaticDataMember = NULL;
        for (SgInitializedName *name : memberVariable->get_variables()) {
          firstNonStaticDataMember = name->get_type();
          break;
        }
      }
      prevModifier = mod;
      haveNonStaticData = true;
    }
  }

  // If the most derived type has non-static data members, then none of the base
  // classes can have non-static members.
  if (haveNonStaticData) {
    vector<SgVariableDeclaration *> allVariableDeclarations =
        GetAllVariableDeclarationsInAncestors(type);
    for (SgVariableDeclaration *memberVariable : allVariableDeclarations) {
      if (memberVariable->get_declarationModifier()
              .get_storageModifier()
              .isStatic())
        continue;
      // ok, we have atleast one non-static data member in the ancestry
      return false;
    }
  } else {
    // no non-static data members in the most derived class and at most one base
    // class with non-static data members
    // Find all superclasses
    const ClassHierarchyWrapper::ClassDefSet &ancestors =
        cachedTypeTraitClassHierarchy(classDef).getAncestorClasses(classDef);
    set<SgClassDefinition *> exclusiveAncestors(ancestors.begin(),
                                                ancestors.end());

    // There can be atmost 1 base class with non-static data members
    int baseClassesWithNonStaticData = 0;
    for (SgClassDefinition *c : exclusiveAncestors) {
      for (SgDeclarationStatement *baseMemberDeclaration : c->get_members()) {
        if (SgVariableDeclaration *baseMemberVariable =
                isSgVariableDeclaration(baseMemberDeclaration)) {
          if (!baseMemberVariable->get_declarationModifier()
                   .get_storageModifier()
                   .isStatic()) {
            baseClassesWithNonStaticData++;
            if (baseClassesWithNonStaticData > 1)
              return false;
            break;
          }
        }
      }
    }
  }

  // All base classes have to be standard layout
  for (SgBaseClass *baseClass : classDef->get_inheritances()) {
    if (!IsStandardLayout(baseClass->get_base_class()->get_type()))
      return false;
  }

  // There should be no base classes of the same type as its first non-static
  // data member
  if (firstNonStaticDataMember) {
    const ClassHierarchyWrapper::ClassDefSet &ancestors =
        cachedTypeTraitClassHierarchy(classDef).getAncestorClasses(classDef);
    set<SgClassDefinition *> exclusiveAncestors(ancestors.begin(),
                                                ancestors.end());

    for (SgClassDefinition *c : exclusiveAncestors) {
      if (c->get_declaration()->get_type()->stripType(
              SgType::STRIP_TYPEDEF_TYPE) ==
          firstNonStaticDataMember->stripType(SgType::STRIP_TYPEDEF_TYPE))
        return false;
    }
  }

  return true;
}

bool IsTrivial(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_MODIFIER_TYPE |
                                             SgType::STRIP_TYPEDEF_TYPE |
                                             SgType::STRIP_ARRAY_TYPE);

  if (isSgTypeVoid(type))
    return false;

  if (isScalarType(type) || isSgPointerType(type) ||
      isSgPointerMemberType(type) || isSgEnumType(type) ||
      isSgTypeNullptr(type))
    return true;

  if (isSgClassType(type) == nullptr)
    return false;
  auto *definition = completeClassDefinitionForType(type);
  auto *source = getEnclosingSourceFile(definition);
  if (source != nullptr && source->get_inputLanguage() == SgFile::e_C_language)
    return true;
  if (!HasTrivialConstructor(type) || !HasTrivialDestructor(type))
    return false;
  bool eligibleCopyMove = false;
  for (const auto *declarations : classMemberDeclarationLists(definition)) {
    if (declarations == nullptr)
      continue;
    for (auto *declaration : *declarations) {
      auto *member = isSgMemberFunctionDeclaration(declaration);
      if (member == nullptr)
        continue;
      const auto &properties = member->get_functionModifier();
      if (properties.getCopyMoveKind() == SgFunctionModifier::e_copy_move_none)
        continue;
      if (properties.isIneligibleSpecialMember())
        continue;
      eligibleCopyMove = true;
      if (!properties.isTrivialSpecialMember())
        return false;
    }
  }
  return eligibleCopyMove;
}

bool IsUnion(const SgType *const inputType) {
  SgType *type = typeForTrait(inputType, SgType::STRIP_TYPEDEF_TYPE);
  return isUnionType(type);
}

} // namespace SageInterface
