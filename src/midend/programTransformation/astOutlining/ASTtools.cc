/**
 *  \file ASTtools.hh
 *
 *  \brief Higher-level AST manipulation support routines.
 *
 *  \author Chunhua Liao <liaoch@cs.uh.edu>, Richard Vuduc
 *  <richie@llnl.gov>
 *
 *  This implementation was extracted by Liao from his ROSE
 *  OpenMP_Translator project.
 */
#include "sage3basic.h"

#include "RoseAst.h"

#include <algorithm>
#include <iostream>

#include <sstream>

#include "ROSE_FALLTHROUGH.h"

#include "ASTtools.hh"

// =====================================================================

using namespace std;

// =====================================================================

SgFunctionDeclaration *ASTtools::canonicalFunctionFamilyDeclaration(
    SgFunctionDeclaration *declaration) {
  if (declaration == NULL)
    return NULL;

  if (SgFunctionDeclaration *first = isSgFunctionDeclaration(
          declaration->get_firstNondefiningDeclaration()))
    return first;

  if (SgFunctionDeclaration *defining =
          isSgFunctionDeclaration(declaration->get_definingDeclaration()))
    return defining;

  return declaration;
}

bool ASTtools::sameFunctionFamily(SgFunctionDeclaration *lhs,
                                  SgFunctionDeclaration *rhs) {
  return lhs != NULL && rhs != NULL &&
         canonicalFunctionFamilyDeclaration(lhs) ==
             canonicalFunctionFamilyDeclaration(rhs);
}

bool ASTtools::isLexicallyWithinFunction(SgFunctionDeclaration *function,
                                         SgFunctionDeclaration *owner) {
  for (; function != NULL;
       function = SageInterface::getEnclosingFunctionDeclaration(function)) {
    if (sameFunctionFamily(function, owner))
      return true;
  }
  return false;
}

// The declaration that the name of a type begins with
static SgDeclarationStatement *firstNamedDeclaration(SgType *type) {
  SgNamedType *named = isSgNamedType(type);
  SgDeclarationStatement *declaration =
      named != NULL ? named->get_declaration() : NULL;
  if (auto *use = isSgNonrealDecl(declaration)) {
    // A dependent name belongs to where its qualifier begins.
    while (auto *qualifier =
               isSgNonrealDecl(SageBuilder::getDeclarationScopeOwner(
                   isSgDeclarationScope(use->get_scope()))))
      use = qualifier;
    if (use->get_is_template_param())
      return NULL;
    declaration = use;
    if (auto *target = use->get_templateDeclaration()) {
      ROSE_ASSERT(target != use);
      // A function has no templates except its template template parameters.
      if (isSgTemplateDeclaration(target))
        return NULL;
      declaration = target;
    }
  }
  return declaration;
}

static SgType *typeOfClass(const SgScopeStatement *scope) {
  auto *record = isSgClassDefinition(scope);
  return record != nullptr ? record->get_declaration()->get_type() : nullptr;
}

SgType *ASTtools::classAround(SgType *type) {
  auto *named = isSgNamedType(type);
  SgDeclarationStatement *declaration =
      named != nullptr ? named->get_declaration() : nullptr;
  if (auto *name = isSgNonrealDecl(declaration))
    declaration = name->get_templateDeclaration();
  return declaration != nullptr ? typeOfClass(declaration->get_scope())
                                : nullptr;
}

// What a dependent name is a member of, if it has a qualifier
static SgType *qualifierOf(SgType *type) {
  auto *named = isSgNonrealType(type);
  if (named == nullptr)
    return nullptr;
  auto *qualifier = isSgNonrealDecl(SageBuilder::getDeclarationScopeOwner(
      isSgDeclarationScope(named->get_declaration()->get_scope())));
  return qualifier != nullptr ? qualifier->get_type() : nullptr;
}

SgFunctionDeclaration *ASTtools::functionOwningHiddenNamedType(SgType *type) {
  SgType *base = type != NULL ? type->findBaseType() : NULL;
  SgDeclarationStatement *declaration = firstNamedDeclaration(base);
  if (declaration == NULL)
    return NULL;

  SgFunctionDeclaration *function =
      SageInterface::getEnclosingFunctionDeclaration(declaration);
  if (function == NULL)
    return NULL;

  for (SgScopeStatement *scope = declaration->get_scope(); scope != NULL;
       scope = scope->get_scope()) {
    if (isSgGlobal(scope) != NULL ||
        isSgNamespaceDefinitionStatement(scope) != NULL)
      return NULL;
    if (sameFunctionFamily(
            SageInterface::getEnclosingFunctionDeclaration(scope, true),
            function))
      return function;
  }

  fprintf(stderr,
          "REX_OUTLINER_INVARIANT[local-type-owner]: named type=%p "
          "declaration=%p function=%p has no exact lexical path to its "
          "owning function\n",
          static_cast<void *>(base), static_cast<void *>(declaration),
          static_cast<void *>(function));
  ROSE_ABORT();
}

SgFunctionParameterList *ASTtools::writtenParameters(SgNode *node) {
  auto *function = isSgFunctionDeclaration(node);
  if (function == nullptr ||
      function->get_parameterList_syntax() == function->get_parameterList())
    return nullptr;
  return function->get_parameterList_syntax();
}

namespace {
class WrittenNodes {
public:
  void collect(SgNode *root) {
    for (SgNode *node : RoseAst(root)) {
      if (isSgType(node))
        continue;
      nodes.push_back(node);
      if (auto *expression = isSgExpression(node))
        if (SgExpression *original = expression->get_originalExpressionTree())
          collect(original);
      if (SgFunctionParameterList *parameters =
              ASTtools::writtenParameters(node))
        collect(parameters);
      for (const auto &member : node->returnDataMemberPointers())
        // The parent of an array's bound is the type.
        if (auto *type = isSgType(member.first);
            type != nullptr && type != node->get_parent())
          collectInType(type);
    }
  }

  std::vector<SgNode *> nodes;

private:
  void collectInType(SgType *type) {
    if (type == nullptr || !visited.insert(type).second)
      return;
    for (SgExpression *expression : ASTtools::expressionsOf(type))
      collect(expression);
    for (SgType *inner : type->getInternalTypes())
      collectInType(inner);
  }

  std::set<SgType *> visited;
};
} // namespace

std::vector<SgTemplateArgument *> ASTtools::templateArgumentsOf(SgType *type) {
  auto *named = isSgNamedType(type);
  return allTemplateArguments(named != nullptr ? named->get_declaration()
                                               : nullptr);
}

std::vector<SgExpression *> ASTtools::expressionsOf(SgType *type) {
  std::vector<SgExpression *> expressions;
  if (auto *array = isSgArrayType(type))
    expressions.push_back(array->get_index());
  else if (auto *deduced = isSgDeclType(type))
    expressions.push_back(deduced->get_base_expression());
  else if (auto *deduced = isSgTypeOfType(type))
    expressions.push_back(deduced->get_base_expression());
  for (SgTemplateArgument *argument : templateArgumentsOf(type))
    expressions.push_back(argument->get_expression());
  expressions.erase(
      std::remove(expressions.begin(), expressions.end(), nullptr),
      expressions.end());
  return expressions;
}

namespace {
class NameSearch {
public:
  explicit NameSearch(const ASTtools::DeclarationTest &matches,
                      bool with_dependent_names = false)
      : matches(matches), with_dependent_names(with_dependent_names) {}

  bool isInType(SgType *type) {
    if (!visited.insert(type).second)
      return false;
    SgDeclarationStatement *declaration = firstNamedDeclaration(type);
    if (declaration != nullptr && matches(declaration))
      return true;
    if (auto *instance = isSgTemplateInstantiationDecl(declaration))
      if (matches(instance->get_templateDeclaration()))
        return true;
    // The name of a member begins with the name of its class.
    for (SgType *owner : {qualifierOf(type), ASTtools::classAround(type)})
      if (owner != nullptr && isInType(owner))
        return true;
    if (auto *parameter = isSgTemplateType(type);
        with_dependent_names && parameter != nullptr &&
        parameter->get_template_parameter() != nullptr)
      if (auto *owner = isSgDeclarationStatement(
              parameter->get_template_parameter()->get_parent()))
        if (matches(owner))
          return true;
    // `std::function<int(int)>` is written in this scope.
    if (auto *function = isSgFunctionType(type);
        with_dependent_names && function != nullptr)
      if (SgScopeStatement *scope =
              function->get_argument_list()->get_source_parameter_scope())
        if (auto *owner =
                SageInterface::getEnclosingNode<SgDeclarationStatement>(
                    scope->get_scope()))
          if (matches(owner))
            return true;
    for (SgTemplateArgument *argument : ASTtools::templateArgumentsOf(type))
      if (argument->get_type() != nullptr && isInType(argument->get_type()))
        return true;
    for (SgExpression *expression : ASTtools::expressionsOf(type))
      if (isInExpression(expression))
        return true;
    const auto parts = type->getInternalTypes();
    return std::any_of(parts.begin(), parts.end(),
                       [this](SgType *part) { return isInType(part); });
  }

  bool isInArgument(const SgTemplateArgument *argument) {
    for (SgType *type :
         {argument->get_type(), argument->get_sourceSpelledType()})
      if (type != nullptr && isInType(type))
        return true;
    return argument->get_expression() != nullptr &&
           isInExpression(argument->get_expression());
  }

private:
  bool isInExpression(SgExpression *expression) {
    for (SgNode *node : ASTtools::writtenNodes(expression)) {
      SgDeclarationStatement *declaration = nullptr;
      const SgScopeStatement *scope = nullptr;
      if (auto *variable = isSgVarRefExp(node)) {
        SgInitializedName *name = variable->get_symbol()->get_declaration();
        declaration = isSgVariableDeclaration(name->get_declaration());
        scope = name->get_scope();
      } else if (auto *enumerator = isSgEnumVal(node))
        declaration = enumerator->get_declaration();
      else if (auto *function = isSgFunctionRefExp(node))
        declaration = function->get_symbol()->get_declaration();
      else if (auto *function = isSgMemberFunctionRefExp(node))
        declaration = function->get_symbol()->get_declaration();
      else if (auto *name = isSgNonrealRefExp(node);
               name != nullptr && with_dependent_names)
        declaration = name->get_symbol()->get_declaration();
      if (declaration != nullptr && matches(declaration))
        return true;
      if (scope == nullptr && declaration != nullptr)
        scope = declaration->get_scope();
      if (SgType *owner = typeOfClass(scope);
          owner != nullptr && isInType(owner))
        return true;
      for (const auto &member : node->returnDataMemberPointers())
        if (auto *type = isSgType(member.first))
          if (isInType(type))
            return true;
    }
    return false;
  }

  const ASTtools::DeclarationTest &matches;
  const bool with_dependent_names;
  std::set<SgType *> visited;
};
} // namespace

bool ASTtools::namesDeclaration(SgType *type, const DeclarationTest &matches) {
  return NameSearch(matches).isInType(type);
}

bool ASTtools::dependsOnDeclaration(const SgTemplateArgument *argument,
                                    const DeclarationTest &matches) {
  return NameSearch(matches, true).isInArgument(argument);
}

const SgTemplateArgumentPtrList &
ASTtools::allTemplateArguments(const SgDeclarationStatement *instance) {
  static const SgTemplateArgumentPtrList none;
  if (auto *type = isSgTemplateInstantiationDecl(instance))
    return type->get_semanticTemplateArguments();
  if (auto *function = isSgTemplateInstantiationFunctionDecl(instance))
    return function->get_deducedTemplateArguments();
  if (auto *member = isSgTemplateInstantiationMemberFunctionDecl(instance))
    return member->get_deducedTemplateArguments();
  if (auto *alias = isSgTemplateInstantiationTypedefDeclaration(instance))
    return alias->get_deducedTemplateArguments();
  if (auto *variable = isSgTemplateVariableDeclaration(instance))
    return variable->get_templateSpecializationArguments();
  if (auto *name = isSgNonrealDecl(instance))
    return name->get_tpl_args();
  return none;
}

SgStatement *ASTtools::statementAtFileScope(SgNode *node) {
  while (!isSgGlobal(node->get_parent()))
    node = node->get_parent();
  return isSgStatement(node);
}

std::set<const SgInitializedName *> ASTtools::capturedVariables(SgNode *tree) {
  std::set<const SgInitializedName *> variables;
  for (SgNode *node : NodeQuery::querySubTree(tree, V_SgLambdaCapture)) {
    auto *capture = isSgLambdaCapture(node);
    auto *variable = isSgVarRefExp(capture->get_capture_variable());
    if (variable != nullptr &&
        (!capture->get_implicit() || !capture->get_capture_by_reference()))
      variables.insert(variable->get_symbol()->get_declaration());
  }
  return variables;
}

bool ASTtools::namesDeclarationAround(SgType *type, SgNode *node) {
  SgStatement *around = statementAtFileScope(node);
  return namesDeclaration(type, [around](SgDeclarationStatement *declaration) {
    return declaration == around ||
           SageInterface::isAncestor(around, declaration);
  });
}

bool ASTtools::isUndeclaredInFront(SgDeclarationStatement *declaration,
                                   SgNode *region) {
  if (isSgVariableDeclaration(declaration) == nullptr &&
      declaration->get_definingDeclaration() != nullptr)
    declaration = declaration->get_definingDeclaration();
  SgStatement *around = statementAtFileScope(region);
  return (declaration == around ||
          SageInterface::isAncestor(around, declaration)) &&
         SageInterface::getEnclosingFunctionDefinition(declaration) == nullptr;
}

bool ASTtools::namesUndeclaredInFront(SgType *type, SgNode *region) {
  return namesDeclaration(type, [region](SgDeclarationStatement *declaration) {
    return isUndeclaredInFront(declaration, region) ||
           (isSgTypedefDeclaration(declaration) != nullptr &&
            SageInterface::isAncestor(statementAtFileScope(region),
                                      declaration));
  });
}

SgValueExp *ASTtools::evaluatedConstant(SgNode *written) {
  for (; isSgExpression(written); written = written->get_parent()) {
    auto *value = isSgValueExp(written->get_parent());
    if (value != nullptr && value->get_originalExpressionTree() == written)
      return value;
  }
  return nullptr;
}

// A dependent name has as many qualifiers as its length says.  It counts all
// scopes, also those without a name.
void ASTtools::writeWholeQualifier(SgNonrealRefExp *name,
                                   bool from_global_scope) {
  int length = from_global_scope;
  SgScopeStatement *scope = name->get_symbol()->get_declaration()->get_scope();
  while (isSgGlobal(scope) == nullptr) {
    // A scope can contain another one for its dependent names.
    auto *declarations = isSgDeclarationScope(scope);
    SgNode *owner = declarations != nullptr
                        ? SageBuilder::getDeclarationScopeOwner(declarations)
                        : nullptr;
    if (auto *outer = isSgNonrealDecl(owner))
      scope = outer->get_scope();
    else if (auto *around = isSgScopeStatement(owner))
      scope = around;
    else if (isSgNamespaceDefinitionStatement(scope) != nullptr)
      scope = scope->get_scope();
    else
      break;
    ++length;
  }
  name->set_explicit_global_qualification(false);
  name->set_explicit_name_qualification_tokens(SgStringList());
  name->set_explicit_name_qualification_length(length);
}

void ASTtools::expandMacrosAround(SgExpression *expression) {
  std::vector<SgMacroExpansionExp *> macros;
  for (SgNode *node = expression; node != nullptr && !isSgStatement(node);
       node = node->get_parent())
    if (auto *macro = isSgMacroExpansionExp(node))
      macros.push_back(macro);
  for (SgMacroExpansionExp *macro : macros)
    SageInterface::expandMacro(macro);
}

std::vector<SgNode *> ASTtools::writtenNodes(SgNode *root) {
  WrittenNodes written;
  written.collect(root);
  return written.nodes;
}

SgFunctionDeclaration *ASTtools::outermostFunction(SgNode *node) {
  SgFunctionDeclaration *function = nullptr;
  for (; node != nullptr; node = node->get_parent())
    if (auto *around = isSgFunctionDeclaration(node))
      function = around;
  return function;
}

std::vector<SgFunctionDefinition *>
ASTtools::outermostFunctions(const std::vector<SgStatement *> &regions) {
  std::vector<SgFunctionDefinition *> functions;
  for (SgStatement *region : regions) {
    SgFunctionDefinition *function = nullptr;
    // Other functions can be inside, as those of lambdas and local classes.
    for (SgNode *node = region; node != nullptr; node = node->get_parent())
      if (auto *definition = isSgFunctionDefinition(node))
        function = definition;
    if (function != nullptr && std::find(functions.begin(), functions.end(),
                                         function) == functions.end())
      functions.push_back(function);
  }
  return functions;
}

bool ASTtools::isConstObj(const SgType *type) {
  bool canFollowIndirection = true;
  for (;;) {
    ROSE_ASSERT(type != nullptr);
    if (const SgTypedefType *alias = isSgTypedefType(type)) {
      type = alias->get_base_type();
    } else if (const SgModifierType *modifier = isSgModifierType(type)) {
      if (modifier->get_typeModifier().get_constVolatileModifier().isConst())
        return true;
      type = modifier->get_base_type();
    } else if (const SgPointerType *pointer = isSgPointerType(type)) {
      if (!canFollowIndirection)
        return false;
      canFollowIndirection = false;
      type = pointer->get_base_type();
    } else if (const SgReferenceType *reference = isSgReferenceType(type)) {
      if (!canFollowIndirection)
        return false;
      canFollowIndirection = false;
      type = reference->get_base_type();
    } else if (const SgArrayType *array = isSgArrayType(type)) {
      type = array->get_base_type();
    } else {
      return false;
    }
  }
}

namespace {
class NamedTemplateParameters {
public:
  void collect(SgNode *root) {
    for (SgNode *node : RoseAst(root)) {
      if (isSgType(node))
        continue;
      if (auto *value = isSgTemplateParameterVal(node))
        names.insert(value->get_template_parameter_name().getString());
      for (const auto &member : node->returnDataMemberPointers())
        if (auto *type = isSgType(member.first))
          collectInType(type);
    }
  }

  std::set<std::string> names;

private:
  void collectInType(SgType *type) {
    if (type == nullptr || !visited.insert(type).second)
      return;
    if (auto *parameter = isSgTemplateType(type)) {
      names.insert(parameter->get_name().getString());
      for (SgTemplateArgument *argument : parameter->get_tpl_args())
        collect(argument);
    } else if (auto *dependent = isSgNonrealType(type)) {
      auto *name = isSgNonrealDecl(dependent->get_declaration());
      while (name != nullptr) {
        if (name->get_is_template_param())
          names.insert(name->get_name().getString());
        for (SgTemplateArgument *argument : name->get_tpl_args())
          collect(argument);
        name = isSgNonrealDecl(SageBuilder::getDeclarationScopeOwner(
            isSgDeclarationScope(name->get_scope())));
      }
    } else if (auto *array = isSgArrayType(type)) {
      if (array->get_index() != nullptr)
        collect(array->get_index());
    } else if (auto *deduced = isSgDeclType(type)) {
      if (deduced->get_base_expression() != nullptr)
        collect(deduced->get_base_expression());
    }
    for (SgType *inner : type->getInternalTypes())
      collectInType(inner);
  }

  std::set<SgType *> visited;
};
} // namespace

std::set<std::string> ASTtools::namedTemplateParameters(SgNode *root) {
  NamedTemplateParameters found;
  found.collect(root);
  return found.names;
}

std::string ASTtools::templateParameterName(const SgTemplateParameter *param) {
  if (param == NULL)
    return "";

  if (SgInitializedName *init_name = param->get_initializedName())
    return init_name->get_name().getString();

  if (SgNonrealType *nonreal_type = isSgNonrealType(param->get_type()))
    return nonreal_type->get_name().getString();

  if (SgTemplateType *template_type = isSgTemplateType(param->get_type()))
    return template_type->get_name().getString();

  if (SgNonrealDecl *nonreal_decl =
          isSgNonrealDecl(param->get_templateDeclaration()))
    return nonreal_decl->get_name().getString();

  if (SgTemplateDeclaration *template_decl =
          isSgTemplateDeclaration(param->get_templateDeclaration()))
    return template_decl->get_name().getString();

  return "";
}

// ========================================================================

const SgFunctionDefinition *ASTtools::findFirstFuncDef(const SgStatement *s) {
  if (s) {
    const SgScopeStatement *scope = s->get_scope();
    const SgFunctionDefinition *def = isSgFunctionDefinition(scope);
    if (def)
      return def;
    else
      return findFirstFuncDef(scope);
  }
  return 0; // Can't find?
}

// ========================================================================

bool ASTtools::isSwitchCond(const SgStatement *s) {
  if (s) {
    const SgSwitchStatement *s_switch = isSgSwitchStatement(s->get_parent());
    return s_switch && s_switch->get_item_selector() == s;
  }
  return false;
}

bool ASTtools::isIfCond(const SgStatement *s) {
  if (s) {
    const SgIfStmt *s_if = isSgIfStmt(s->get_parent());
    return s_if && s_if->get_conditional() == s;
  }
  return false;
}

bool ASTtools::isWhileCond(const SgStatement *s) {
  if (s) {
    const SgNode *s_par = s->get_parent();
    if (isSgWhileStmt(s_par)) {
      const SgWhileStmt *s_while = isSgWhileStmt(s_par);
      ROSE_ASSERT(s_while);
      return s_while && s_while->get_condition() == s;
    } else if (isSgDoWhileStmt(s_par)) {
      const SgDoWhileStmt *s_while = isSgDoWhileStmt(s_par);
      ROSE_ASSERT(s_while);
      return s_while && s_while->get_condition() == s;
    }
  }
  return false;
}

string ASTtools::toStringFileLoc(const SgLocatedNode *n) {
  stringstream s;
  if (n) {
    string sep(" ");
    switch (n->variantT()) {
    case V_SgVarRefExp: {
      const SgVarRefExp *ref = isSgVarRefExp(n);
      ROSE_ASSERT(ref);
      const SgVariableSymbol *sym = ref->get_symbol();
      ROSE_ASSERT(sym);
      s << "'" << sym->get_name().getString() << '\'';
    } break;
    case V_SgFunctionRefExp: {
      const SgFunctionRefExp *ref = isSgFunctionRefExp(n);
      ROSE_ASSERT(ref);
      const SgFunctionSymbol *sym = ref->get_symbol();
      ROSE_ASSERT(sym);
      s << "'" << sym->get_name().getString() << '\'';
    }
      ROSE_FALLTHROUGH;
    default:
      sep = "";
      break;
    }

    const Sg_File_Info *start = n->get_startOfConstruct();
    s << sep << (const void *)n << ":<" << n->class_name() << ">"
      << " [" << start->get_raw_filename() << ':' << start->get_raw_line();
    const Sg_File_Info *end = n->get_endOfConstruct();
    if (end && end->get_raw_line() > start->get_raw_line())
      s << "--" << end->get_raw_line();
    s << "]";
  }
  return s.str();
}

void ASTtools::separateDeclarations(SgDeclarationGroupStatement *group) {
  // A label belongs to one statement.
  SageInterface::separateFromLabel(group);
  SgEmptyDeclaration *place = SageBuilder::buildEmptyDeclaration(
      SgEmptyDeclaration::e_empty_declaration_source_semicolon);
  SageInterface::replaceStatement(group, place, true);
  bool is_first = true;
  for (SgDeclarationStatement *member :
       group->release_declarations_after_surface_removal()) {
    SageInterface::insertStatementBefore(place, member);
    // Only the first member can define a type for all of them.
    if (auto *function = isSgFunctionDeclaration(member); !is_first && function)
      function->set_needs_definitions_for_return_type(false);
    is_first = false;
  }
  SageInterface::removeStatement(place, true);
}

void ASTtools::separateDeclaration(SgDeclarationStatement *declaration) {
  auto *group = isSgDeclarationGroupStatement(declaration->get_parent());
  SgNode *init =
      group != nullptr ? group->get_parent() : declaration->get_parent();
  if (isSgForInitStatement(init) != nullptr) {
    auto *loop = isSgStatement(init->get_parent());
    SgBasicBlock *block = SageBuilder::buildBasicBlock();
    SageInterface::replaceStatement(loop, block);
    SageInterface::movePreprocessingInfo(loop, block);
    SageInterface::appendStatement(loop, block);
    if (group != nullptr)
      SageInterface::moveVariableDeclarationGroup(group, block);
    else
      SageInterface::moveVariableDeclaration(
          isSgVariableDeclaration(declaration), block);
  }
  if (group != nullptr)
    separateDeclarations(group);
}

void ASTtools::removeRegisterHint(SgInitializedName *variable) {
  auto remove = [](SgStorageModifier &storage) {
    if (storage.isRegister())
      storage.setDefault();
  };
  auto names_register = [](SgInitializedName *variable) {
    return !variable->get_register_name_string().empty();
  };
  if (names_register(variable))
    return;
  remove(variable->get_storageModifier());
  auto *declaration = isSgVariableDeclaration(variable->get_parent());
  if (declaration == nullptr)
    return;
  std::vector<SgDeclarationStatement *> declarations = {declaration};
  // All declarations of a group have the same specifiers.
  if (auto *group = isSgDeclarationGroupStatement(declaration->get_parent())) {
    const auto &members = group->get_declarations();
    if (std::none_of(members.begin(), members.end(),
                     [&](SgDeclarationStatement *member) {
                       auto *other = isSgVariableDeclaration(member);
                       return other != nullptr &&
                              names_register(other->get_variables().front());
                     })) {
      declarations.assign(members.begin(), members.end());
      declarations.push_back(group);
    } else if (isSgForInitStatement(group->get_parent())) {
      // It must stay one statement.
      return;
    } else {
      separateDeclarations(group);
    }
  }
  for (SgDeclarationStatement *member : declarations)
    remove(member->get_declarationModifier().get_storageModifier());
}

// eof
