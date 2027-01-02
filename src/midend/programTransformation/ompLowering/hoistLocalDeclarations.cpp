// Outlining moves a region into a function of its own, which can't see the
// types and functions that the function around the region declares.  Before
// anything is outlined, the declarations of such types move to the scope around
// that function, under names that nothing else uses, and so do the prototypes
// and the static variables of which every thread has its own.
#include "sage3basic.h"

#include "ASTtools.hh"
#include "Outliner.hh"
#include "RoseAst.h"
#include "omp_lowering.h"

#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <unordered_set>
#include <vector>

bool OmpSupport::isOutlinedRegion(SgStatement *directive) {
  switch (directive->variantT()) {
  case V_SgOmpParallelStatement:
  case V_SgOmpTeamsStatement:
  case V_SgOmpDistributeParallelForStatement:
  case V_SgOmpTaskStatement:
  case V_SgOmpTargetStatement:
  case V_SgOmpTargetTeamsStatement:
  case V_SgOmpTargetParallelStatement:
  case V_SgOmpTargetTeamsDistributeStatement:
  case V_SgOmpTargetParallelForStatement:
  case V_SgOmpTargetTeamsDistributeParallelForStatement:
    return true;
  default:
    return false;
  }
}

namespace {

SgDeclarationStatement *definitionOrSelf(SgDeclarationStatement *declaration) {
  SgDeclarationStatement *definition = declaration->get_definingDeclaration();
  return definition != nullptr ? definition : declaration;
}

// The statement, or the definition that a variable's declaration contains,
// which has to move for the declared type to move.
SgDeclarationStatement *
movableDeclaration(SgDeclarationStatement *declaration) {
  declaration = definitionOrSelf(declaration);
  for (SgNode *around = declaration->get_parent();
       !isSgFunctionDefinition(around) && !isSgGlobal(around);
       around = around->get_parent())
    if (auto *record = isSgClassDefinition(around))
      declaration = record->get_declaration();
  if (auto *alias = isSgTypedefDeclaration(declaration->get_parent()))
    declaration = alias;
  if (isSgTypedefDeclaration(declaration))
    if (auto *group = isSgDeclarationGroupStatement(declaration->get_parent()))
      declaration = group;
  return declaration;
}

// The statement of a block that declares only functions, one of them this one
SgDeclarationStatement *prototypeStatement(SgFunctionDeclaration *function) {
  SgDeclarationStatement *statement = function;
  if (auto *group = isSgDeclarationGroupStatement(function->get_parent())) {
    for (SgDeclarationStatement *member : group->get_declarations())
      if (isSgFunctionDeclaration(member) == nullptr)
        return nullptr;
    statement = group;
  }
  return isSgBasicBlock(statement->get_parent()) != nullptr ? statement
                                                            : nullptr;
}

// The functions that such a statement declares
std::vector<SgFunctionDeclaration *>
declaredFunctions(SgDeclarationStatement *statement) {
  std::vector<SgFunctionDeclaration *> result;
  if (auto *function = isSgFunctionDeclaration(statement))
    result.push_back(function);
  if (auto *group = isSgDeclarationGroupStatement(statement))
    for (SgDeclarationStatement *member : group->get_declarations())
      if (auto *function = isSgFunctionDeclaration(member))
        result.push_back(function);
  return result;
}

// The function that contains a node, and that no other function contains
SgFunctionDeclaration *outermostFunction(SgNode *node) {
  SgFunctionDeclaration *result = nullptr;
  while (auto *outer = SageInterface::getEnclosingFunctionDeclaration(
             result != nullptr ? result : node))
    result = outer;
  return result;
}

// Does the source declare a function ahead of its definition?
bool hasPrototypeAhead(SgFunctionDeclaration *function) {
  for (SgNode *node = function; !isSgGlobal(node); node = node->get_parent()) {
    auto *scope = isSgScopeStatement(node->get_parent());
    if (scope == nullptr)
      continue;
    for (SgStatement *statement : scope->generateStatementList()) {
      if (statement == node)
        break;
      auto *prototype = isSgFunctionDeclaration(statement);
      if (prototype != nullptr &&
          prototype->get_firstNondefiningDeclaration() ==
              function->get_firstNondefiningDeclaration())
        return true;
    }
  }
  return false;
}

// Would other code call another function, or would there be two default
// arguments, if a prototype moved from its block to the scope of its function?
// Only C++ has either.
bool isOnlyForBlock(SgDeclarationStatement *statement) {
  if (!SageInterface::is_Cxx_language())
    return false;
  const auto has_default = [](SgFunctionDeclaration *declaration) {
    const auto &parameters = declaration->get_parameterList()->get_args();
    return std::any_of(parameters.begin(), parameters.end(),
                       [](SgInitializedName *parameter) {
                         return parameter->get_initializer() != nullptr;
                       });
  };
  std::unordered_set<SgNode *> in_block;
  for (SgStatement *neighbor :
       isSgBasicBlock(statement->get_parent())->get_statements())
    if (auto *declaration = isSgDeclarationStatement(neighbor))
      for (SgFunctionDeclaration *function : declaredFunctions(declaration))
        in_block.insert(function->get_firstNondefiningDeclaration());
  for (SgFunctionDeclaration *prototype : declaredFunctions(statement)) {
    for (SgScopeStatement *scope = prototype->get_scope();;
         scope = scope->get_scope()) {
      for (SgNode *node : scope->get_symbol_table()->get_symbolSet()) {
        auto *other = isSgFunctionSymbol(node);
        if (other != nullptr && other->get_name() == prototype->get_name() &&
            in_block.count(
                other->get_declaration()->get_firstNondefiningDeclaration()) ==
                0)
          return true;
      }
      if (isSgGlobal(scope))
        break;
    }
    if (!has_default(prototype))
      continue;
    for (SgNode *node : NodeQuery::querySubTree(
             SageInterface::getEnclosingSourceFile(prototype),
             V_SgFunctionDeclaration)) {
      auto *other = isSgFunctionDeclaration(node);
      if (other != prototype &&
          other->get_firstNondefiningDeclaration() ==
              prototype->get_firstNondefiningDeclaration() &&
          has_default(other))
        return true;
    }
  }
  return false;
}

// Finds out whether a type in a function uses members that a class shares with
// the function, but not with everybody.  Outside of the function, the type
// can't use them.
class RestrictedMembers {
public:
  explicit RestrictedMembers(SgDeclarationStatement *local) : local(local) {}

  bool used() const {
    for (SgNode *node : ASTtools::writtenNodes(local)) {
      if (restricted(usedDeclaration(node), node))
        return true;
      if (auto *variable = isSgInitializedName(node))
        if (restricted(destructor(variable->get_type()), node))
          return true;
      // The type of another expression isn't written.
      if (isSgExpression(node) && !isSgCastExp(node) && !isSgNewExp(node) &&
          !isSgSizeOfOp(node) && !isSgAlignOfOp(node))
        continue;
      for (const auto &member : node->returnDataMemberPointers())
        if (restricted(isSgType(member.first), node))
          return true;
    }
    return false;
  }

private:
  static SgDeclarationStatement *usedDeclaration(SgNode *node) {
    if (auto *variable = isSgVarRefExp(node))
      return variable->get_symbol()->get_declaration()->get_declaration();
    if (auto *function = isSgMemberFunctionRefExp(node))
      return function->get_symbol()->get_declaration();
    if (auto *constructor = isSgConstructorInitializer(node))
      return constructor->get_declaration();
    if (auto *enumerator = isSgEnumVal(node))
      return enumerator->get_declaration();
    if (auto *base = isSgBaseClass(node))
      return base->get_base_class();
    return nullptr;
  }

  static SgDeclarationStatement *destructor(SgType *type) {
    auto *object = isSgClassType(type->stripType(SgType::STRIP_ARRAY_TYPE |
                                                 SgType::STRIP_MODIFIER_TYPE |
                                                 SgType::STRIP_TYPEDEF_TYPE));
    auto *declaration = object != nullptr
                            ? isSgClassDeclaration(object->get_declaration())
                            : nullptr;
    return declaration != nullptr
               ? SageInterface::getDefaultDestructor(declaration)
               : nullptr;
  }

  // An alias stands for a type that its user needs no access to.
  bool restricted(SgType *type, SgNode *use) const {
    if (type == nullptr)
      return false;
    if (auto *named = isSgNamedType(type)) {
      SgDeclarationStatement *declaration = named->get_declaration();
      if (auto *instantiation = isSgTemplateInstantiationDecl(declaration))
        for (auto *argument : instantiation->get_templateArguments())
          if (restricted(argument->get_type(), use))
            return true;
      return restricted(declaration, use);
    }
    if (auto *function = isSgFunctionType(type)) {
      for (SgType *parameter : function->get_arguments())
        if (restricted(parameter, use))
          return true;
      return restricted(function->get_return_type(), use);
    }
    if (auto *member = isSgPointerMemberType(type))
      return restricted(member->get_class_type(), use) ||
             restricted(member->get_base_type(), use);
    if (auto *modifier = isSgModifierType(type))
      return restricted(modifier->get_base_type(), use);
    if (auto *pointer = isSgPointerType(type))
      return restricted(pointer->get_base_type(), use);
    if (auto *reference = isSgReferenceType(type))
      return restricted(reference->get_base_type(), use);
    if (auto *reference = isSgRvalueReferenceType(type))
      return restricted(reference->get_base_type(), use);
    if (auto *array = isSgArrayType(type))
      return restricted(array->get_base_type(), use);
    return false;
  }

  bool restricted(SgDeclarationStatement *member, SgNode *use) const {
    if (member == nullptr)
      return false;
    auto *owner = isSgClassDefinition(member->get_scope());
    const SgAccessModifier &access =
        member->get_declarationModifier().get_accessModifier();
    if (owner == nullptr || (!access.isPrivate() && !access.isProtected()) ||
        SageInterface::getEnclosingFunctionDefinition(owner) != nullptr)
      return false;
    // A type keeps the access to the protected members of its base classes.
    if (access.isProtected())
      for (SgNode *around = use; around != local->get_parent();
           around = around->get_parent())
        if (auto *definition = isSgClassDefinition(around))
          if (SageInterface::derivesFrom(definition, owner->get_declaration()))
            return false;
    return true;
  }

  SgDeclarationStatement *local;
};

// The declaration of a static variable in a function, if every thread has its
// own.  Its address would lead to the variable of one thread.
SgVariableDeclaration *localThreadVariable(SgInitializedName *variable) {
  auto *declaration = isSgVariableDeclaration(variable->get_declaration());
  if (declaration == nullptr ||
      SageInterface::getEnclosingFunctionDefinition(declaration) == nullptr ||
      isSgClassDefinition(variable->get_scope()))
    return nullptr;
  return OmpSupport::isThreadLocal(variable) ? declaration : nullptr;
}

SgInitializedName *firstDeclaration(SgInitializedName *variable) {
  while (variable->get_prev_decl_item() != nullptr)
    variable = variable->get_prev_decl_item();
  return variable;
}

bool isExtern(SgVariableDeclaration *declaration) {
  return declaration->get_declarationModifier()
      .get_storageModifier()
      .isExtern();
}

// Collects the declarations in a function that a region of the function uses,
// and those that these need.
class LocalDeclarations {
public:
  explicit LocalDeclarations(SgStatement *region) : region(region) {
    // A lambda can use what the functions around it declare.
    for (SgNode *node :
         NodeQuery::querySubTree(outermostFunction(region)->get_definition(),
                                 V_SgFunctionDeclaration)) {
      auto *prototype = isSgFunctionDeclaration(node);
      if (isSgClassDefinition(prototype->get_scope()) == nullptr)
        prototypes[prototype->get_firstNondefiningDeclaration()].push_back(
            prototype);
    }
    for (SgNode *node :
         NodeQuery::querySubTree(outermostFunction(region)->get_definition(),
                                 V_SgInitializedName)) {
      auto *variable = isSgInitializedName(node);
      SgVariableDeclaration *declaration = localThreadVariable(variable);
      if (declaration != nullptr)
        thread_declarations[firstDeclaration(variable)].push_back(declaration);
    }
    visit(region);
    // The outlined function can't declare a function of the source by itself.
    for (const auto &family : prototypes)
      for (SgFunctionDeclaration *prototype : family.second)
        if (SageInterface::isAncestor(region, prototype))
          visitPrototype(prototype);
  }

  // The prototypes that stay in their block
  const std::vector<SgFunctionDeclaration *> &remainingPrototypes() const {
    return remaining;
  }

  // The variables that have to move out of the function
  const std::unordered_set<SgNode *> &threadVariables() const {
    return thread_variables;
  }

  // The declarations that can move out of the function
  std::vector<SgDeclarationStatement *> movable() {
    for (bool changed = true; changed;) {
      changed = false;
      for (auto &entry : found) {
        Needs &needs = entry.second;
        if (needs.function)
          continue;
        for (SgDeclarationStatement *other : needs.declarations)
          needs.function |= found.at(other).function;
        changed |= needs.function;
      }
    }
    std::vector<SgDeclarationStatement *> result;
    for (const auto &entry : found)
      if (!entry.second.function)
        result.push_back(entry.first);
    return result;
  }

private:
  struct Needs {
    std::vector<SgDeclarationStatement *> declarations;
    // Something that only the function has, such as a variable
    bool function = false;
  };

  void visit(SgNode *root) {
    for (SgNode *node : ASTtools::writtenNodes(root)) {
      if (auto *enumerator = isSgEnumVal(node))
        visitType(enumerator->get_declaration());
      if (auto *reference = isSgVarRefExp(node)) {
        SgInitializedName *variable =
            reference->get_symbol()->get_declaration();
        visitType(variable->get_type());
        const auto known = thread_declarations.find(firstDeclaration(variable));
        if (known != thread_declarations.end()) {
          for (SgVariableDeclaration *declaration : known->second)
            if (!SageInterface::isAncestor(region, declaration)) {
              thread_variables.insert(declaration);
              visitDeclaration(declaration);
            }
        } else if (current != nullptr &&
                   !SageInterface::isAncestor(current, variable) &&
                   SageInterface::getEnclosingFunctionDefinition(variable,
                                                                 true))
          found[current].function = true;
      }
      if (auto *reference = isSgFunctionRefExp(node))
        visitFunction(reference->get_symbol()->get_declaration());
      if (auto *reference = isSgMemberFunctionRefExp(node))
        visitFunction(reference->get_symbol()->get_declaration());
      for (const auto &member : node->returnDataMemberPointers())
        if (auto *type = isSgType(member.first))
          visitType(type);
    }
  }

  void visitType(SgType *type) {
    if (type == nullptr || !types.insert(type).second)
      return;
    if (auto *array = isSgArrayType(type))
      if (array->get_index() != nullptr)
        visit(array->get_index());
    if (auto *named = isSgNamedType(type))
      visitType(named->get_declaration());
    for (SgType *inner : type->getInternalTypes())
      visitType(inner);
  }

  void visitType(SgDeclarationStatement *declaration) {
    // A dependent name declares nothing.
    if (declaration == nullptr || isSgNonrealDecl(declaration))
      return;
    // The class of a lambda stays with it.
    if (auto *record = isSgClassDeclaration(declaration))
      if (record->get_class_type() == SgClassDeclaration::e_lambda_closure) {
        if (current != nullptr &&
            !SageInterface::isAncestor(current, declaration))
          found[current].function = true;
        return;
      }
    declaration = movableDeclaration(declaration);
    // The types of the region or of the declaration move with it.
    SgStatement *user = current != nullptr ? current : region;
    if (SageInterface::getEnclosingFunctionDefinition(declaration) != nullptr &&
        !SageInterface::isAncestor(user, declaration))
      visitDeclaration(declaration);
  }

  void visitFunction(SgFunctionDeclaration *used) {
    // The call of a static member function names its class.
    if (auto *record = isSgClassDefinition(used->get_scope()))
      return visitType(record->get_declaration());
    SgDeclarationStatement *first = used->get_firstNondefiningDeclaration();
    auto family = prototypes.find(first);
    if (family != prototypes.end()) {
      for (SgFunctionDeclaration *prototype : family->second)
        visitPrototype(prototype);
    } else if (current != nullptr) {
      for (auto *around =
               SageInterface::getEnclosingFunctionDeclaration(current);
           around != nullptr;
           around = SageInterface::getEnclosingFunctionDeclaration(around))
        if (around->get_firstNondefiningDeclaration() == first &&
            !hasPrototypeAhead(around))
          found[current].function = true;
    }
  }

  void visitPrototype(SgFunctionDeclaration *prototype) {
    SgDeclarationStatement *statement = prototypeStatement(prototype);
    if (statement != nullptr && !RestrictedMembers(statement).used() &&
        !isOnlyForBlock(statement))
      visitDeclaration(statement);
    else if (current != nullptr)
      found[current].function = true;
    else
      remaining.push_back(prototype);
  }

  void visitDeclaration(SgDeclarationStatement *declaration) {
    if (declaration == current)
      return;
    if (current != nullptr)
      found[current].declarations.push_back(declaration);
    if (!found.emplace(declaration, Needs()).second)
      return;
    std::unordered_set<SgNode *> outer_types;
    outer_types.swap(types);
    SgDeclarationStatement *outer = current;
    current = declaration;
    visit(declaration);
    current = outer;
    outer_types.swap(types);
  }

  SgStatement *region;
  std::unordered_set<SgNode *> thread_variables;
  // Blocks can declare a variable again that is defined elsewhere.
  std::map<SgInitializedName *, std::vector<SgVariableDeclaration *>>
      thread_declarations;
  std::map<SgDeclarationStatement *, std::vector<SgFunctionDeclaration *>>
      prototypes;
  std::vector<SgFunctionDeclaration *> remaining;
  std::map<SgDeclarationStatement *, Needs> found;
  // The declaration that is visited, or null for the region, and its types
  SgDeclarationStatement *current = nullptr;
  std::unordered_set<SgNode *> types;
};

// Calls visit(tokens) for each qualifier that the source writes in a node;
// the result tells whether it changed the tokens.
template <class Visit> void visitQualifiers(SgNode *node, Visit visit) {
  auto expression = [&](auto *use) {
    if (use == nullptr || use->get_explicit_global_qualification())
      return;
    SgStringList tokens = use->get_explicit_name_qualification_tokens();
    if (visit(tokens))
      use->set_explicit_name_qualification_tokens(tokens);
  };
  auto type = [&](auto *use) {
    if (use != nullptr && !use->get_source_type_global_qualification())
      visit(use->get_source_type_qualification_tokens());
  };
  auto name = [&](auto *use) {
    if (use != nullptr && !use->get_source_name_global_qualification())
      visit(use->get_source_name_qualification_tokens());
  };
  auto base = [&](auto *use) {
    if (use != nullptr && !use->get_source_base_type_global_qualification())
      visit(use->get_source_base_type_qualification_tokens());
  };
  expression(isSgCastExp(node));
  expression(isSgConstructorInitializer(node));
  expression(isSgEnumVal(node));
  expression(isSgFunctionRefExp(node));
  expression(isSgMemberFunctionRefExp(node));
  expression(isSgNewExp(node));
  expression(isSgNonrealRefExp(node));
  expression(isSgTemplateFunctionRefExp(node));
  expression(isSgTemplateMemberFunctionRefExp(node));
  expression(isSgTypeRequirement(node));
  expression(isSgVarRefExp(node));
  type(isSgBaseClass(node));
  type(isSgFunctionTypeArgument(node));
  type(isSgInitializedName(node));
  type(isSgTemplateArgument(node));
  name(isSgDeclarationStatement(node));
  name(isSgInitializedName(node));
  base(isSgTypedefDeclaration(node));
  base(isSgPointerMemberType(node));
  if (auto *function = isSgFunctionDeclaration(node))
    if (!function->get_source_return_type_global_qualification())
      visit(function->get_source_return_type_qualification_tokens());
  if (auto *member = isSgPointerMemberType(node))
    if (!member->get_source_class_type_global_qualification())
      visit(member->get_source_class_type_qualification_tokens());
}

// Can other files define another function with the same name and type?
bool belongsToFile(SgFunctionDeclaration *function) {
  for (SgDeclarationStatement *declaration :
       {function->get_firstNondefiningDeclaration(),
        function->get_definingDeclaration()})
    if (declaration->get_declarationModifier().get_storageModifier().isStatic())
      return true;
  for (SgNode *node = function; node != nullptr; node = node->get_parent())
    if (auto *space = isSgNamespaceDeclarationStatement(node))
      if (space->get_isUnnamedNamespace())
        return true;
  return false;
}

// Moves types and variables out of a function, to the scope around it.
class Hoist {
public:
  Hoist(SgFunctionDeclaration *function,
        const std::unordered_set<SgNode *> &declarations)
      : function(function), declarations(declarations),
        target(isSgScopeStatement(function->get_parent())) {
    // In C++, a name has one meaning in the whole program.  An inline function
    // has the same types in every file, and a static one has its own.
    if (SageInterface::is_Cxx_language()) {
      std::string owner = function->get_qualified_name().getString() +
                          function->get_type()->get_mangled().getString();
      if (belongsToFile(function))
        owner += SageInterface::getEnclosingSourceFile(target)->getFileName();
      suffix = std::to_string(std::hash<std::string>()(owner)) + "__";
    }
  }

  void run() {
    // In source order, so that each run chooses the same names
    for (SgNode *declaration : RoseAst(function->get_definition()))
      if (declarations.count(declaration) != 0)
        for (SgNode *node : RoseAst(declaration))
          if (isLocalType(node) &&
              SageInterface::getEnclosingFunctionDefinition(node) ==
                  SageInterface::getEnclosingFunctionDefinition(declaration))
            chooseName(isSgDeclarationStatement(node));
    // The tokens of the function have the old names.
    if (!names.empty())
      function->get_definition()->get_body()->set_isModified(true);
    if (!qualifiers.empty())
      for (SgNode *node : ASTtools::writtenNodes(function->get_definition()))
        renameQualifiers(node, node);

    // The other declarations of the types move along.  The source has all of
    // them in an order that works.
    std::vector<SgDeclarationStatement *> types;
    std::vector<SgDeclarationStatement *> statements;
    const auto add = [&](SgDeclarationStatement *statement) {
      if (std::find(statements.begin(), statements.end(), statement) ==
          statements.end())
        statements.push_back(statement);
    };
    for (SgNode *node : RoseAst(function->get_definition())) {
      auto *type = isLocalType(node) ? isSgDeclarationStatement(node) : nullptr;
      const bool moves =
          type != nullptr &&
          names.count(type->get_firstNondefiningDeclaration()) != 0;
      if (moves)
        types.push_back(type);
      if (declarations.count(node) != 0 ||
          (moves && isSgBasicBlock(node->get_parent()))) {
        // The type that the declaration of a variable defines gets its own.
        if (auto *variable = isSgVariableDeclaration(node))
          if (auto *defined = variable->get_baseTypeDefiningDeclaration())
            add(defined);
        add(isSgDeclarationStatement(node));
      }
    }
    // The lines in front of a statement stay behind, at a statement of its
    // scope.
    for (SgDeclarationStatement *statement : statements) {
      // extern "C" int f() { int g(int); }  g has C linkage, too.  A static
      // function has none.
      const std::vector<SgFunctionDeclaration *> functions =
          declaredFunctions(statement);
      if (SageInterface::isInExternC(statement) &&
          std::any_of(
              functions.begin(), functions.end(),
              [](SgFunctionDeclaration *function) {
                SgDeclarationStatement *defined =
                    function->get_definingDeclaration();
                return !SageInterface::isStatic(
                           function->get_firstNondefiningDeclaration()) &&
                       (defined == nullptr ||
                        !SageInterface::isStatic(defined));
              })) {

        SageInterface::setExternC(statement);
        for (SgFunctionDeclaration *function : functions)
          SageInterface::setExternC(function);
      }
      if (isSgVariableDeclaration(statement->get_parent()) == nullptr)
        SageInterface::detachStatement(statement);
    }
    for (SgDeclarationStatement *type : types) {
      // The first, nondefining declaration of a tag can be hidden.
      moveToTarget(
          isSgDeclarationStatement(type->get_firstNondefiningDeclaration()));
      moveToTarget(type);
    }
    for (SgDeclarationStatement *statement : statements) {
      Outliner::forgetWrittenNames(statement);
      if (auto *variable = isSgVariableDeclaration(statement->get_parent()))
        separate(statement, variable);
      if (auto *group = isSgDeclarationGroupStatement(statement))
        group->set_scope(target);
      if (auto *variable = isSgVariableDeclaration(statement))
        moveToTarget(variable);
      SageInterface::insertStatementBefore(function, statement);
    }
  }

private:
  bool isLocalType(SgNode *node) const {
    auto *declaration = isSgDeclarationStatement(node);
    return (isSgClassDeclaration(declaration) ||
            isSgEnumDeclaration(declaration) ||
            isSgTypedefDeclaration(declaration)) &&
           !isSgClassDefinition(declaration->get_scope());
  }

  std::string unusedName(const std::string &name) {
    std::string candidate;
    do
      candidate = name + "__local__" + std::to_string(++count) + "__" + suffix;
    while (SageInterface::lookupSymbolInParentScopes(candidate, target) !=
           nullptr);
    return candidate;
  }

  void chooseName(SgDeclarationStatement *type) {
    SgNode *family = type->get_firstNondefiningDeclaration();
    if (names.count(family) != 0)
      return;
    const SgName old_name = SageInterface::get_name(type);
    names[family] = unusedName(old_name);
    if (SageInterface::is_Cxx_language())
      qualifiers[{type->get_scope(), old_name}] = names[family];
  }

  // Qualifiers name a type by its first component.  A type or a template
  // argument is written where `use` is.
  void renameQualifiers(SgNode *node, SgNode *use) {
    visitQualifiers(node, [&](SgStringList &tokens) {
      if (tokens.empty())
        return false;
      const SgName name = tokens.front().substr(0, tokens.front().rfind("::"));
      for (SgNode *around = use; around != function;
           around = around->get_parent()) {
        auto *scope = isSgScopeStatement(around);
        if (scope == nullptr)
          continue;
        auto renamed = qualifiers.find({scope, name});
        if (renamed != qualifiers.end()) {
          tokens.front() = renamed->second.getString() + "::";
          return true;
        }
        SgSymbolTable *table = scope->get_symbol_table();
        if (table->find_class(name) || table->find_enum(name) ||
            table->find_typedef(name))
          break;
      }
      return false;
    });
    for (const auto &member : node->returnDataMemberPointers())
      if (auto *type = isSgType(member.first))
        renameQualifiersInType(type, use);
  }

  void renameQualifiersInType(SgType *type, SgNode *use) {
    if (type == nullptr || !visited.insert(type).second)
      return;
    if (isSgPointerMemberType(type))
      renameQualifiers(type, use);
    if (auto *named = isSgNamedType(type))
      if (auto *instantiation =
              isSgTemplateInstantiationDecl(named->get_declaration()))
        for (auto *argument : instantiation->get_templateArguments())
          renameQualifiers(argument, use);
    if (auto *function_type = isSgFunctionType(type))
      for (auto *argument : function_type->get_argument_list()
                                ->get_argument_qualification_use_sites())
        renameQualifiers(argument, use);
    for (SgType *inner : type->getInternalTypes())
      renameQualifiersInType(inner, use);
  }

  // Constructors and destructors are stored under the name of their class.
  void renameSpecialMembers(SgClassDefinition *definition, const SgName &name) {
    std::vector<SgFunctionSymbol *> special;
    for (SgNode *symbol : definition->get_symbol_table()->get_symbolSet())
      if (auto *member = isSgFunctionSymbol(symbol)) {
        const auto &kind =
            member->get_declaration()->get_specialFunctionModifier();
        if (kind.isConstructor() || kind.isDestructor())
          special.push_back(member);
      }
    for (SgFunctionSymbol *symbol : special) {
      SgFunctionDeclaration *member = symbol->get_declaration();
      const SgName member_name =
          member->get_specialFunctionModifier().isDestructor() ? "~" + name
                                                               : name;
      definition->remove_symbol(symbol);
      for (auto *part : {member->get_firstNondefiningDeclaration(),
                         member->get_definingDeclaration()})
        if (part != nullptr)
          isSgFunctionDeclaration(part)->set_name(member_name);
      definition->insert_symbol(member_name, symbol);
    }
  }

  // Takes a type out of the declaration of the variable that defines it.
  static void separate(SgDeclarationStatement *type,
                       SgVariableDeclaration *variable) {
    variable->release_baseTypeDefiningDeclaration();
    if (auto *record = isSgClassDeclaration(type))
      record->set_isAutonomousDeclaration(true);
    else
      isSgEnumDeclaration(type)->set_isAutonomousDeclaration(true);
    // Its tokens belong to the variable's declaration.
    type->set_isModified(true);
  }

  void moveToTarget(SgDeclarationStatement *type) {
    SgScopeStatement *source = type->get_scope();
    if (source == target || isSgClassDefinition(source))
      return;
    // The declarations of a tag share a symbol, which the first one moves.
    SgSymbol *symbol = type->get_symbol_from_symbol_table();
    if (symbol != nullptr && symbol->get_parent() != source->get_symbol_table())
      symbol = nullptr;
    if (symbol != nullptr)
      source->remove_symbol(symbol);
    const bool hidden = isSgAuxiliaryDeclarationList(type->get_parent());
    if (hidden)
      SageBuilder::detachAuxiliaryDeclaration(source, type);

    // Only a type that a variable's declaration defined has to get a name.
    const bool needs_name =
        isSgVariableDeclaration(definitionOrSelf(type)->get_parent());
    const SgName name = names.at(type->get_firstNondefiningDeclaration());
    if (auto *record = isSgClassDeclaration(type)) {
      record->set_name(name);
      record->set_isUnNamed(record->get_isUnNamed() && !needs_name);
      record->set_scope(target);
      if (record->get_definition() != nullptr)
        renameSpecialMembers(record->get_definition(), name);
    } else if (auto *enumeration = isSgEnumDeclaration(type)) {
      enumeration->set_name(name);
      enumeration->set_isUnNamed(enumeration->get_isUnNamed() && !needs_name);
      enumeration->set_scope(target);
      if (!enumeration->get_isScopedEnum())
        moveEnumerators(enumeration, source);
    } else {
      isSgTypedefDeclaration(type)->set_name(name);
      isSgTypedefDeclaration(type)->set_scope(target);
    }
    if (symbol != nullptr)
      target->insert_symbol(name, symbol);
    if (hidden)
      SageBuilder::attachAuxiliaryDeclaration(target, type);
  }

  void moveToTarget(SgVariableDeclaration *declaration) {
    // A variable that is defined elsewhere doesn't belong to the function.
    if (isExtern(declaration))
      return;
    for (SgInitializedName *variable : declaration->get_variables()) {
      SgSymbol *symbol = variable->get_symbol_from_symbol_table();
      ASSERT_not_null(symbol);
      variable->get_scope()->remove_symbol(symbol);
      const SgName name = unusedName(variable->get_name().getString());
      variable->set_name(name);
      variable->set_scope(target);
      target->insert_symbol(name, symbol);
    }
  }

  void moveEnumerators(SgEnumDeclaration *enumeration,
                       SgScopeStatement *source) {
    std::map<std::string, SgName> renamed;
    for (SgInitializedName *enumerator : enumeration->get_enumerators()) {
      SgSymbol *symbol = enumerator->get_symbol_from_symbol_table();
      ASSERT_not_null(symbol);
      source->remove_symbol(symbol);
      const SgName name = unusedName(enumerator->get_name().getString());
      renamed[enumerator->get_name().getString()] = name;
      enumerator->set_name(name);
      enumerator->set_scope(target);
      target->insert_symbol(name, symbol);
    }
    if (renamed.empty())
      return;
    // Types contain uses too, in the bounds of arrays.
    VariantVector kind(V_SgEnumVal);
    for (SgNode *node : NodeQuery::queryMemoryPool(kind)) {
      auto *use = isSgEnumVal(node);
      if (use->get_declaration() != nullptr &&
          use->get_declaration()->get_firstNondefiningDeclaration() ==
              enumeration->get_firstNondefiningDeclaration())
        use->set_name(renamed.at(use->get_name().getString()));
    }
  }

  SgFunctionDeclaration *function;
  const std::unordered_set<SgNode *> &declarations;
  SgScopeStatement *target;
  std::string suffix;
  int count = 0;
  std::map<SgNode *, SgName> names;
  std::map<std::pair<SgScopeStatement *, SgName>, SgName> qualifiers;
  std::unordered_set<SgNode *> visited;
};

// Can a declaration move ahead of the outermost function around it?
bool canMoveAhead(SgDeclarationStatement *declaration) {
  SgNode *outermost = declaration;
  while (auto *function =
             SageInterface::getEnclosingFunctionDeclaration(outermost)) {
    if (isSgTemplateFunctionDeclaration(function) ||
        isSgTemplateMemberFunctionDeclaration(function) ||
        isSgTemplateInstantiationFunctionDecl(function) ||
        isSgTemplateInstantiationMemberFunctionDecl(function))
      return false;
    outermost = function;
  }
  return isSgGlobal(outermost->get_parent()) ||
         isSgNamespaceDefinitionStatement(outermost->get_parent());
}

} // namespace

void OmpSupport::hoistLocalDeclarations(SgSourceFile *file) {
  // The generated code takes the addresses of variables that clauses name or
  // that several threads use.
  for (SgNode *variable : NodeQuery::querySubTree(file, V_SgInitializedName))
    ASTtools::removeRegisterHint(isSgInitializedName(variable));

  std::map<SgFunctionDeclaration *, std::unordered_set<SgNode *>> declarations;
  std::vector<SgFunctionDeclaration *> functions;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgOmpExecStatement)) {
    auto *directive = isSgStatement(node);
    if (!isOutlinedRegion(directive) || !directive->isOutputInCodeGeneration())
      continue;
    if (const char *unsupported = Outliner::unsupportedCode(directive))
      failUnsupportedClause(directive, unsupported);
    LocalDeclarations used(directive);
    std::vector<SgFunctionDeclaration *> remaining = used.remainingPrototypes();
    size_t thread_variables = 0;
    const std::vector<SgDeclarationStatement *> movable = used.movable();
    for (SgDeclarationStatement *declaration : movable) {
      // The class has to be ahead of what its function declares, and behind it.
      SgFunctionDeclaration *user =
          SageInterface::getEnclosingFunctionDeclaration(declaration);
      if (std::any_of(movable.begin(), movable.end(),
                      [&](SgDeclarationStatement *other) {
                        return SageInterface::isAncestor(other, user);
                      }))
        failUnsupportedClause(
            directive, "a declaration in a member function of a local class");
      SgFunctionDeclaration *function = outermostFunction(declaration);
      if (!canMoveAhead(declaration)) {
        // The outlined function uses what a typedef stands for, and other
        // types are its template arguments.  A kernel is no template.
        if (isSgTypedefDeclaration(declaration) == nullptr &&
            (leafConstructs(directive) & kTarget) != 0)
          failUnsupportedClause(directive,
                                "a local type of a function inside a class");
        for (SgFunctionDeclaration *prototype : declaredFunctions(declaration))
          remaining.push_back(prototype);
        continue;
      }
      if (used.threadVariables().count(declaration) != 0) {
        // All files share the variable of an inline function.  An initializer
        // that isn't constant runs when the thread reaches the declaration.
        auto *variable = isSgVariableDeclaration(declaration);
        const SgInitializedNamePtrList &variables = variable->get_variables();
        if ((function->get_functionModifier().isInline() &&
             !belongsToFile(function) && !isExtern(variable)) ||
            std::any_of(variables.begin(), variables.end(),
                        [](const SgInitializedName *variable) {
                          return variable->get_needs_code_at_run_time();
                        }))
          continue;
        ++thread_variables;
      }
      if (declarations.count(function) == 0)
        functions.push_back(function);
      if (declarations[function].insert(declaration).second &&
          RestrictedMembers(declaration).used())
        failUnsupportedClause(
            directive, "a local type that uses private or protected members");
    }
    // The outlined function, which is global, declares these functions again.
    for (SgFunctionDeclaration *prototype : remaining)
      if (SageInterface::is_Cxx_language() &&
          !isSgGlobal(prototype->get_scope()))
        failUnsupportedClause(
            directive, "a function of a namespace that a block declares");
    if (thread_variables != used.threadVariables().size())
      failUnsupportedClause(directive,
                            "a thread-local variable of this function");
  }
  for (SgFunctionDeclaration *function : functions) {
    for (SgNode *declaration : declarations[function])
      if (isSgVariableDeclaration(declaration))
        if (auto *group =
                isSgDeclarationGroupStatement(declaration->get_parent()))
          separateDeclarations(group);
    Hoist(function, declarations[function]).run();
  }
}
