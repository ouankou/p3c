// A file for outlined functions starts as a copy of the source file.  The
// source file keeps the definitions of the global variables, and the copy gets
// declarations of them.

#include "omp_lowering.h"

#include "sage3basic.h"

#include "Outliner.hh"
#include "sageBuilder.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace SageInterface;

namespace {

SgInitializedName *getVariable(SgVariableDeclaration *declaration) {
  ROSE_ASSERT(declaration->get_variables().size() == 1);
  return declaration->get_variables().front();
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

bool isNumber(SgType *type) {
  type = Rose::AST::unspelledType(type);
  return isSgEnumType(type) != nullptr ||
         (isScalarType(type) && !isPointerType(type));
}

bool isInline(SgFunctionDeclaration *function) {
  return function->get_functionModifier().isInline() ||
         function->get_is_constexpr();
}

bool belongsToFile(SgDeclarationStatement *declaration) {
  return isStatic(declaration) || isInUnnamedNamespace(declaration);
}

// Does each file have its own object, or can each file define the same one?
bool everyFileDefines(SgVariableDeclaration *declaration) {
  SgInitializedName *variable = getVariable(declaration);
  // inline int first = next();  template <> int count<int> = next();
  if (declaration->get_inline_kind() !=
          SgVariableDeclaration::inline_kind::none ||
      declaration->get_specialization() ==
          SgDeclarationStatement::e_specialization)
    return !variable->get_needs_code_at_run_time();
  if (isSgTemplateVariableDeclaration(declaration) != nullptr ||
      declaration->get_specialization() !=
          SgDeclarationStatement::e_no_specialization ||
      !declaration->get_sourceSpelledTemplateHeaders().empty())
    return true;
  if (!is_Cxx_language())
    return declaration->get_is_constexpr() || isStatic(declaration);
  if (isSgClassDefinition(variable->get_scope()) != nullptr)
    return false;
  // The names of other files can't mean an unnamed type.
  if (OmpSupport::getUnnamedType(variable->get_type()) != nullptr)
    return true;
  // The rest of the file only needs the values that constant expressions use.
  return (declaration->get_is_constexpr() ||
          (isFileConstant(declaration) && isNumber(variable->get_type()))) &&
         !OmpSupport::needsSourceFile(declaration);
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

bool OmpSupport::needsSourceFile(SgVariableDeclaration *declaration) {
  SgInitializedName *variable = getVariable(declaration);
  // Code must not run in each file.
  //   static logger log("file");
  //   const int first = next();
  if (variable->get_needs_code_at_run_time())
    return true;
  if (variable->get_initializer() == nullptr)
    return false;
  // static constexpr command commands[] = {{"help", print_help}};
  for (SgNode *node :
       NodeQuery::querySubTree(variable->get_initializer(), V_SgExpression)) {
    if (auto *use = isSgFunctionRefExp(node)) {
      // Only the written declarations of a function have its storage class.
      SgFunctionDeclaration *function = use->get_symbol()->get_declaration();
      if (auto *definition =
              isSgFunctionDeclaration(function->get_definingDeclaration()))
        function = definition;
      if (belongsToFile(function) && !isInline(function))
        return true;
    } else if (auto *use = isSgVarRefExp(node)) {
      SgInitializedName *used = use->get_symbol()->get_declaration();
      auto *other = isSgVariableDeclaration(used->get_declaration());
      if (used != variable && other != nullptr &&
          isInNamespace(used->get_scope()) &&
          (belongsToFile(other) || isFileConstant(other)) &&
          !everyFileDefines(other))
        return true;
    }
  }
  return false;
}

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
  SgInitializedName *variable = getVariable(declaration);
  declaration->set_inline_kind(SgVariableDeclaration::inline_kind::none);
  // The declaration of a static member has no storage class to change.
  if (isInNamespace(declaration->get_scope())) {
    setExtern(declaration);
    if (SgDeclarationGroupStatement *group = getVariableGroup(declaration))
      setExtern(group);
  }
  // The type of `auto x = 1;` comes from the initializer.
  variable->set_auto_decltype(nullptr);
  if (declaration->get_is_constexpr()) {
    declaration->set_is_constexpr(false);
    // Other types can't use a type with a written function prototype.
    SgType *type = variable->get_type();
    if (!isConstType(type) && !type->has_source_prototype())
      variable->set_type(SageBuilder::buildConstType(type));
  }
  SgInitializer *initializer = variable->get_initializer();
  if (initializer == nullptr)
    return;
  ROSE_ASSERT(initializer->get_parent() == variable);
  variable->set_initializer(nullptr);
  discardAST(initializer);
}

void OmpSupport::declareFunctionsExternally(SgSourceFile *file) {
  if (!is_Cxx_language())
    return;
  // template class list<int>;
  for (SgNode *node : NodeQuery::querySubTree(
           file, V_SgTemplateInstantiationDirectiveStatement))
    isSgTemplateInstantiationDirectiveStatement(node)->set_do_not_instantiate(
        true);
  for (SgFunctionDeclaration *function : generateFunctionDefinitionsList(file))
    if (isInNamespace(function->get_scope()) && isStatic(function) &&
        !isInline(function) &&
        isSgTemplateFunctionDeclaration(function) == nullptr &&
        isSgTemplateInstantiationFunctionDecl(function) == nullptr) {
      Outliner::forgetCaptures(function);
      replaceFunctionDefinitionWithDeclaration(function);
    }
}

void OmpSupport::declareVariablesExternally(SgSourceFile *file) {
  const int physical_file = file->get_file_info()->get_physical_file_id();
  std::vector<SgVariableDeclaration *> declarations;
  std::set<SgStatement *> defined;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgVariableDeclaration)) {
    auto *declaration = isSgVariableDeclaration(node);
    // What a header or the program itself declares
    const int declared_in =
        declaration->get_file_info()->get_physical_file_id();
    if (hasAuxiliaryOwner(declaration) ||
        (declared_in >= 0 && declared_in != physical_file))
      continue;
    // struct counter { static inline int first = next(); };
    if (!isInNamespace(declaration->get_scope()) &&
        (isSgClassDefinition(declaration->get_scope()) == nullptr ||
         declaration->get_inline_kind() ==
             SgVariableDeclaration::inline_kind::none))
      continue;
    declarations.push_back(declaration);
    if (everyFileDefines(declaration))
      defined.insert(declaration);
  }
  for (SgVariableDeclaration *declaration : declarations) {
    if (defined.count(declaration) != 0) {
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
                      [&](SgDeclarationStatement *member) {
                        return defined.count(member) != 0;
                      }))
        separateDeclarations(group);
    }
    if (SgScopeStatement::isEquivalentScope(
            getVariable(declaration)->get_scope(), declaration->get_scope())) {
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
