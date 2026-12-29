// A file for outlined functions starts as a copy of the source file.  The
// source file keeps the definitions of the global variables, and the copy gets
// declarations of them.

#include "omp_lowering.h"

#include "sage3basic.h"

#include "sageBuilder.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"

#include <algorithm>
#include <map>
#include <string>

using namespace SageInterface;

namespace {

SgInitializedName *getVariable(SgVariableDeclaration *declaration) {
  ROSE_ASSERT(declaration->get_variables().size() == 1);
  return declaration->get_variables().front();
}

bool isUnnamedType(SgType *type) {
  auto *named = isSgNamedType(type->stripType(
      SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_REFERENCE_TYPE |
      SgType::STRIP_RVALUE_REFERENCE_TYPE | SgType::STRIP_POINTER_TYPE |
      SgType::STRIP_ARRAY_TYPE | SgType::STRIP_DECLTYPE_TYPE));
  if (named == nullptr)
    return false;
  if (auto *record = isSgClassDeclaration(named->get_declaration()))
    return record->get_isUnNamed();
  auto *enumeration = isSgEnumDeclaration(named->get_declaration());
  return enumeration != nullptr && enumeration->get_isUnNamed();
}

bool isInUnnamedNamespace(SgNode *node) {
  for (; node != nullptr; node = node->get_parent())
    if (auto *space = isSgNamespaceDeclarationStatement(node))
      if (space->get_isUnnamedNamespace())
        return true;
  return false;
}

// Is this a constant that belongs to the file alone?
bool isFileConstant(SgVariableDeclaration *declaration) {
  SgInitializedName *variable = getVariable(declaration);
  SgType *type = variable->get_type();
  while (auto *array = isSgArrayType(Rose::AST::unspelledType(type)))
    type = array->get_base_type();
  if (!isConstType(type) || isVolatileType(type) || isExtern(declaration))
    return false;
  // extern const int x;
  // const int x = 1;
  while ((variable = variable->get_prev_decl_item()) != nullptr)
    if (isExtern(isSgDeclarationStatement(variable->get_parent())))
      return false;
  return true;
}

// Does each file have its own object, or can each file define the same one?
bool everyFileDefines(SgVariableDeclaration *declaration) {
  if (declaration->get_is_constexpr() ||
      declaration->get_inline_kind() !=
          SgVariableDeclaration::inline_kind::none ||
      isSgTemplateVariableDeclaration(declaration) != nullptr ||
      declaration->get_specialization() !=
          SgDeclarationStatement::e_no_specialization ||
      !declaration->get_sourceSpelledTemplateHeaders().empty())
    return true;
  if (!is_Cxx_language())
    return isStatic(declaration);
  SgInitializedName *variable = getVariable(declaration);
  if (isSgClassDefinition(variable->get_scope()) != nullptr)
    return false;
  // The names of other files can't mean this type.
  if (isUnnamedType(variable->get_type()))
    return true;
  // Code must not run in each file.
  //   static logger log("file");
  //   const int first = next();
  return (isStatic(declaration) || isInUnnamedNamespace(declaration) ||
          isFileConstant(declaration)) &&
         !variable->get_needs_code_at_run_time();
}

bool isInNamespace(const SgScopeStatement *scope) {
  return isSgGlobal(scope) != nullptr ||
         isSgNamespaceDefinitionStatement(scope) != nullptr;
}

SgArrayType *arrayWithoutBound(SgInitializedName *variable) {
  auto *array = isSgArrayType(Rose::AST::unspelledType(variable->get_type()));
  return array != nullptr && array->get_index() == nullptr ? array : nullptr;
}

template <class Visit> void visitOpenArrays(SgSourceFile *file, Visit visit) {
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgVariableDeclaration)) {
    SgInitializedName *variable = getVariable(isSgVariableDeclaration(node));
    if (isInNamespace(variable->get_scope()) &&
        arrayWithoutBound(variable) != nullptr)
      visit(variable);
  }
}

} // namespace

SgDeclarationGroupStatement *
OmpSupport::getVariableGroup(SgVariableDeclaration *declaration) {
  auto *group = isSgDeclarationGroupStatement(declaration->get_parent());
  if (group == nullptr)
    return nullptr;
  group->validate();
  const auto &members = group->get_declarations();
  if (std::none_of(members.begin(), members.end(),
                   [](SgDeclarationStatement *member) {
                     return isSgFunctionDeclaration(member) != nullptr;
                   }))
    return group;
  separateDeclarations(group);
  return nullptr;
}

void OmpSupport::declareExternally(SgVariableDeclaration *declaration) {
  setExtern(declaration);
  if (SgDeclarationGroupStatement *group = getVariableGroup(declaration))
    setExtern(group);
  SgInitializedName *variable = getVariable(declaration);
  // The type of `auto x = 1;` comes from the initializer.
  variable->set_auto_decltype(nullptr);
  SgInitializer *initializer = variable->get_initializer();
  if (initializer == nullptr)
    return;
  ROSE_ASSERT(initializer->get_parent() == variable);
  variable->set_initializer(nullptr);
  discardAST(initializer);
}

void OmpSupport::declareVariablesExternally(SgSourceFile *file) {
  const int physical_file = file->get_file_info()->get_physical_file_id();
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgVariableDeclaration)) {
    auto *declaration = isSgVariableDeclaration(node);
    // What a header or the program itself declares
    const int declared_in =
        declaration->get_file_info()->get_physical_file_id();
    SgScopeStatement *scope = declaration->get_scope();
    if (!isInNamespace(scope) || hasAuxiliaryOwner(declaration) ||
        (declared_in >= 0 && declared_in != physical_file))
      continue;
    if (everyFileDefines(declaration)) {
      // Two files can only define the same specialization if it is inline.
      if (declaration->get_specialization() ==
              SgDeclarationStatement::e_specialization &&
          !isStatic(declaration) &&
          declaration->get_inline_kind() ==
              SgVariableDeclaration::inline_kind::none)
        declaration->set_inline_kind(
            SgVariableDeclaration::inline_kind::written);
      continue;
    }
    if (auto *group =
            isSgDeclarationGroupStatement(declaration->get_parent())) {
      // const int x = 1, *p = &x;
      const auto &members = group->get_declarations();
      if (std::any_of(members.begin(), members.end(),
                      [](SgDeclarationStatement *member) {
                        auto *other = isSgVariableDeclaration(member);
                        return other != nullptr && everyFileDefines(other);
                      }))
        separateDeclarations(group);
    }
    if (getVariable(declaration)->get_scope() == scope) {
      declareExternally(declaration);
      continue;
    }
    // int C::x = 1;  The class has the declaration.
    if (auto *group = isSgDeclarationGroupStatement(declaration->get_parent()))
      separateDeclarations(group);
    removeStatement(declaration, true);
    discardAST(declaration);
  }
}

void OmpSupport::completeArrays(SgSourceFile *source, SgSourceFile *outlined) {
  std::map<std::string, SgExpression *> bounds;
  visitOpenArrays(source, [&](SgInitializedName *variable) {
    SgExpression *value = variable->get_initializer();
    if (auto *assignment = isSgAssignInitializer(value))
      value = assignment->get_operand();
    if (value == nullptr)
      return;
    // Only instances of a template know the number of elements.
    if (auto *complete = isSgArrayType(value->get_type()))
      bounds[variable->get_qualified_name().getString()] =
          complete->get_index();
  });
  visitOpenArrays(outlined, [&](SgInitializedName *variable) {
    const auto bound = bounds.find(variable->get_qualified_name().getString());
    if (bound == bounds.end() || variable->get_initializer() != nullptr)
      return;
    ASSERT_not_null(bound->second);
    // The qualifiers of an array are those of its elements.
    SgType *element = arrayWithoutBound(variable)->get_base_type();
    if (isConstType(variable->get_type()) && !isConstType(element))
      element = SageBuilder::buildConstType(element);
    if (isVolatileType(variable->get_type()) && !isVolatileType(element))
      element = SageBuilder::buildVolatileType(element);
    variable->set_type(
        SageBuilder::buildArrayType(element, copyExpression(bound->second)));
  });
}
