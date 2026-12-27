// Outlining moves a region into a function of its own, which can't see the
// types that the function around the region declares.  Before anything is
// outlined, the declarations of such types move to the scope around that
// function, under names that nothing else uses.
#include "sage3basic.h"

#include "ASTtools.hh"
#include "Outliner.hh"
#include "RoseAst.h"
#include "omp_lowering.h"

#include <functional>
#include <map>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

bool isOutlined(SgStatement *directive) {
  switch (directive->variantT()) {
  case V_SgOmpParallelStatement:
  case V_SgOmpTaskStatement:
  case V_SgOmpTaskloopStatement:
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

// Can the code ahead of a function use a function that the code in it uses?
// The function itself, and one with a prototype in a block, may be unknown
// there.
bool declaredAhead(SgFunctionDeclaration *used, SgFunctionDeclaration *place) {
  SgDeclarationStatement *first = used->get_firstNondefiningDeclaration();
  if (first != place->get_firstNondefiningDeclaration() &&
      SageInterface::getEnclosingFunctionDefinition(first) == nullptr)
    return true;
  for (SgNode *node = place; !isSgGlobal(node); node = node->get_parent()) {
    auto *scope = isSgScopeStatement(node->get_parent());
    if (scope == nullptr)
      continue;
    for (SgStatement *statement : scope->generateStatementList()) {
      if (statement == node)
        break;
      auto *function = isSgFunctionDeclaration(statement);
      if (function != nullptr &&
          function->get_firstNondefiningDeclaration() == first)
        return true;
    }
  }
  return false;
}

// Collects the declarations around a function's region that the region's types
// come from.
class LocalTypes {
public:
  explicit LocalTypes(SgStatement *region) : region(region) { visit(region); }

  const std::vector<SgDeclarationStatement *> &declarations() const {
    return found;
  }
  bool dependsOnFunction() const { return depends_on_function; }

private:
  void visit(SgNode *root) {
    for (SgNode *node : ASTtools::writtenNodes(root)) {
      if (auto *enumerator = isSgEnumVal(node))
        visitDeclaration(enumerator->get_declaration());
      if (auto *reference = isSgVarRefExp(node)) {
        SgInitializedName *variable =
            reference->get_symbol()->get_declaration();
        visitType(variable->get_type());
        // A moved declaration can't use a variable of the function.
        if (root != region && !SageInterface::isAncestor(root, variable) &&
            SageInterface::getEnclosingFunctionDefinition(variable, true))
          depends_on_function = true;
      }
      if (auto *reference = isSgFunctionRefExp(node))
        if (root != region &&
            !declaredAhead(
                reference->get_symbol()->get_declaration(),
                SageInterface::getEnclosingFunctionDeclaration(region)))
          depends_on_function = true;
      for (const auto &member : node->returnDataMemberPointers())
        if (auto *type = isSgType(member.first))
          visitType(type);
    }
  }

  void visitType(SgType *type) {
    if (type == nullptr || !visited.insert(type).second)
      return;
    if (auto *array = isSgArrayType(type))
      if (array->get_index() != nullptr)
        visit(array->get_index());
    if (auto *named = isSgNamedType(type))
      visitDeclaration(named->get_declaration());
    for (SgType *inner : type->getInternalTypes())
      visitType(inner);
  }

  void visitDeclaration(SgDeclarationStatement *declaration) {
    // A dependent name declares nothing.
    if (declaration == nullptr || isSgNonrealDecl(declaration))
      return;
    // The class of a lambda stays with it.
    if (auto *record = isSgClassDeclaration(declaration))
      if (record->get_class_type() == SgClassDeclaration::e_lambda_closure) {
        depends_on_function |= !SageInterface::isAncestor(region, declaration);
        return;
      }
    declaration = movableDeclaration(declaration);
    if (SageInterface::isAncestor(region, declaration) ||
        SageInterface::getEnclosingFunctionDefinition(declaration) == nullptr ||
        !visited.insert(declaration).second)
      return;
    visit(declaration);
    found.push_back(declaration);
  }

  SgStatement *region;
  std::vector<SgDeclarationStatement *> found;
  std::unordered_set<SgNode *> visited;
  bool depends_on_function = false;
};

bool derivesFrom(SgClassDefinition *derived, SgClassDeclaration *base) {
  for (SgBaseClass *parent : derived->get_inheritances()) {
    SgClassDeclaration *declaration = parent->get_base_class();
    if (declaration == nullptr)
      continue;
    if (declaration->get_firstNondefiningDeclaration() ==
        base->get_firstNondefiningDeclaration())
      return true;
    auto *definition =
        isSgClassDeclaration(declaration->get_definingDeclaration());
    if (definition != nullptr &&
        derivesFrom(definition->get_definition(), base))
      return true;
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
          if (derivesFrom(definition, owner->get_declaration()))
            return false;
    return true;
  }

  SgDeclarationStatement *local;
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

// Moves types out of a function, to the scope around it.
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
          if (isLocalType(node))
            chooseName(isSgDeclarationStatement(node));
    if (!qualifiers.empty())
      for (SgNode *node : ASTtools::writtenNodes(function->get_definition()))
        renameQualifiers(node, node);

    // The other declarations of the types move along.  The source has all of
    // them in an order that works.
    std::vector<SgDeclarationStatement *> types;
    std::vector<SgDeclarationStatement *> statements;
    for (SgNode *node : RoseAst(function->get_definition())) {
      auto *type = isLocalType(node) ? isSgDeclarationStatement(node) : nullptr;
      const bool moves =
          type != nullptr &&
          names.count(type->get_firstNondefiningDeclaration()) != 0;
      if (moves)
        types.push_back(type);
      if (declarations.count(node) != 0 ||
          (moves && isSgBasicBlock(node->get_parent())))
        statements.push_back(isSgDeclarationStatement(node));
    }
    for (SgDeclarationStatement *type : types) {
      // The first, nondefining declaration of a tag can be hidden.
      moveToTarget(
          isSgDeclarationStatement(type->get_firstNondefiningDeclaration()));
      moveToTarget(type);
    }
    for (SgDeclarationStatement *statement : statements) {
      Outliner::forgetWrittenNames(statement);
      detach(statement);
      if (auto *group = isSgDeclarationGroupStatement(statement))
        group->set_scope(target);
      SageInterface::insertStatementBefore(function, statement);
    }
  }

private:
  bool isLocalType(SgNode *node) const {
    auto *declaration = isSgDeclarationStatement(node);
    return (isSgClassDeclaration(declaration) ||
            isSgEnumDeclaration(declaration) ||
            isSgTypedefDeclaration(declaration)) &&
           !isSgClassDefinition(declaration->get_scope()) &&
           SageInterface::getEnclosingFunctionDefinition(declaration) ==
               function->get_definition();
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

  static void detach(SgDeclarationStatement *declaration) {
    if (auto *variable = isSgVariableDeclaration(declaration->get_parent())) {
      variable->release_baseTypeDefiningDeclaration();
      if (auto *record = isSgClassDeclaration(declaration))
        record->set_isAutonomousDeclaration(true);
      else
        isSgEnumDeclaration(declaration)->set_isAutonomousDeclaration(true);
    } else {
      SageInterface::detachStatement(declaration);
    }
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

} // namespace

void OmpSupport::hoistLocalTypes(SgSourceFile *file) {
  std::map<SgFunctionDeclaration *, std::unordered_set<SgNode *>> declarations;
  std::vector<SgFunctionDeclaration *> functions;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgOmpExecStatement)) {
    auto *directive = isSgStatement(node);
    if (!isOutlined(directive) || !directive->isOutputInCodeGeneration())
      continue;
    if (Outliner::copiedThis(directive) != nullptr)
      failUnsupportedClause(directive, "a lambda that captures `*this`");
    LocalTypes types(directive);
    // The outliner reports a region that needs a type which can't move.
    if (types.dependsOnFunction())
      continue;
    for (SgDeclarationStatement *declaration : types.declarations()) {
      auto *function =
          SageInterface::getEnclosingFunctionDeclaration(declaration);
      const bool from_template =
          isSgTemplateFunctionDeclaration(function) ||
          isSgTemplateMemberFunctionDeclaration(function) ||
          isSgTemplateInstantiationFunctionDecl(function) ||
          isSgTemplateInstantiationMemberFunctionDecl(function);
      if (from_template ||
          (!isSgGlobal(function->get_parent()) &&
           !isSgNamespaceDefinitionStatement(function->get_parent())))
        continue;
      if (declarations.count(function) == 0)
        functions.push_back(function);
      if (declarations[function].insert(declaration).second &&
          RestrictedMembers(declaration).used())
        failUnsupportedClause(
            directive, "a local type that uses private or protected members");
    }
  }
  for (SgFunctionDeclaration *function : functions)
    Hoist(function, declarations[function]).run();
}
