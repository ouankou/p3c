#include "directiveNames.h"

#include "argumentConversions.h"
#include "directiveExpressionTypes.h"
#include "functionTemplates.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <set>

namespace {

[[noreturn]] void fail(const std::string &message) {
  std::cerr << "REX_OMP_AST_INVARIANT[sage-name-lookup]: " << message << '\n';
  ROSE_ABORT();
}

// The number of the first token of the statement that contains the node, 0 if
// it isn't written in the source
unsigned sourceOrder(SgNode *node) {
  SgStatement *statement = isSgStatement(node);
  if (statement == nullptr)
    statement = SageInterface::getEnclosingStatement(node);
  Sg_File_Info *start =
      statement != nullptr ? statement->get_startOfConstruct() : nullptr;
  return start != nullptr ? start->get_source_sequence_number() : 0;
}

bool isValue(SgSymbol *symbol) {
  // A constructor has no name.
  if (auto *function = isSgFunctionSymbol(symbol))
    return !function->get_declaration()
                ->get_specialFunctionModifier()
                .isConstructor();
  return isSgVariableSymbol(symbol) != nullptr ||
         isSgEnumFieldSymbol(symbol) != nullptr;
}

bool isTag(SgSymbol *symbol) {
  return isSgClassSymbol(symbol) != nullptr ||
         isSgEnumSymbol(symbol) != nullptr;
}

bool isTypedef(SgSymbol *symbol) {
  return isSgTypedefSymbol(symbol) != nullptr;
}

bool isFreeFunction(SgSymbol *symbol) {
  return isSgFunctionSymbol(symbol) != nullptr &&
         isSgMemberFunctionSymbol(symbol) == nullptr;
}

SgNamespaceDefinitionStatement *
namespaceScope(SgNamespaceDeclarationStatement *declaration) {
  if (declaration != nullptr && declaration->get_definition() == nullptr)
    declaration = isSgNamespaceDeclarationStatement(
        declaration->get_definingDeclaration());
  SgNamespaceDefinitionStatement *definition =
      declaration != nullptr ? declaration->get_definition() : nullptr;
  if (definition == nullptr || definition->get_global_definition() == nullptr)
    fail("a namespace has no canonical definition");
  return definition->get_global_definition();
}

// The scope with the symbols of all definitions of a namespace
SgScopeStatement *canonicalScope(SgScopeStatement *scope) {
  if (auto *definition = isSgNamespaceDefinitionStatement(scope))
    return namespaceScope(definition->get_namespaceDeclaration());
  return scope;
}

bool isAround(SgScopeStatement *outer, SgScopeStatement *inner) {
  while (inner != outer && isSgGlobal(inner) == nullptr)
    inner = canonicalScope(inner->get_scope());
  return inner == outer;
}

bool isNamespace(SgScopeStatement *scope) {
  return isSgGlobal(scope) != nullptr ||
         isSgNamespaceDefinitionStatement(scope) != nullptr;
}

SgClassDefinition *definitionOf(SgClassDeclaration *declaration) {
  if (declaration != nullptr &&
      declaration->get_definingDeclaration() != nullptr)
    declaration = isSgClassDeclaration(declaration->get_definingDeclaration());
  return declaration != nullptr ? declaration->get_definition() : nullptr;
}

SgEnumDeclaration *definitionOf(SgEnumDeclaration *declaration) {
  if (declaration != nullptr &&
      declaration->get_definingDeclaration() != nullptr)
    return isSgEnumDeclaration(declaration->get_definingDeclaration());
  return declaration;
}

bool hasVirtualBase(SgClassDefinition *definition, SgClassDefinition *base) {
  for (SgBaseClass *parent : definition->get_inheritances()) {
    SgClassDefinition *parent_definition =
        definitionOf(isSgClassDeclaration(parent->get_base_class()));
    if (parent_definition != nullptr &&
        ((parent_definition == base &&
          parent->get_baseClassModifier()->isVirtual()) ||
         hasVirtualBase(parent_definition, base)))
      return true;
  }
  return false;
}

// The inline namespaces that are declared directly in the scope: their names
// count as names of the scope.
std::vector<SgNamespaceDeclarationStatement *>
inlineNamespaces(SgScopeStatement *scope) {
  std::vector<SgNamespaceDeclarationStatement *> result;
  if (isNamespace(scope))
    for (SgStatement *statement : statementsOf(scope))
      if (auto *inner = isSgNamespaceDeclarationStatement(statement))
        if (inner->get_isInlinedNamespace())
          result.push_back(inner);
  return result;
}

// Removes the functions of base classes that a function of the class itself
// hides
void removeHidden(std::vector<SgSymbol *> &symbols, SgScopeStatement *scope) {
  if (isSgClassDefinition(scope) == nullptr)
    return;
  const auto isOwn = [scope](SgFunctionSymbol *function) {
    return function->get_declaration()->get_scope() == scope;
  };
  const std::vector<SgSymbol *> all = symbols;
  const auto isHidden = [&all, &isOwn](SgSymbol *symbol) {
    auto *function = isSgFunctionSymbol(symbol);
    return function != nullptr && !isOwn(function) &&
           std::any_of(all.begin(), all.end(), [&](SgSymbol *other) {
             auto *own = isSgFunctionSymbol(other);
             return own != nullptr && isOwn(own) &&
                    isHiding(own->get_declaration(),
                             function->get_declaration());
           });
  };
  symbols.erase(std::remove_if(symbols.begin(), symbols.end(), isHidden),
                symbols.end());
}

std::vector<SgSymbol *> usedSymbols(SgUsingDeclarationStatement *used,
                                    const std::string &name);

// The functions called name that the using declaration finds in a scope. In a
// namespace, those are the ones that are declared before it.
std::vector<SgSymbol *> usedFunctions(SgUsingDeclarationStatement *used,
                                      SgScopeStatement *scope,
                                      const std::string &name) {
  std::vector<SgSymbol *> result;
  const auto add = [&result](SgSymbol *symbol) {
    if (isSgFunctionSymbol(symbol) != nullptr &&
        std::find(result.begin(), result.end(), symbol) == result.end())
      result.push_back(symbol);
  };
  const auto range =
      scope->get_symbol_table()->get_table()->equal_range(SgName(name));
  for (auto entry = range.first; entry != range.second; ++entry) {
    SgSymbol *symbol = entry->second;
    if (auto *alias = isSgAliasSymbol(symbol))
      symbol = alias->get_base();
    auto *overload = isSgFunctionSymbol(symbol);
    if (overload == nullptr)
      continue;
    SgDeclarationStatement *declaration = overload->get_declaration();
    if (auto *first = declaration->get_firstNondefiningDeclaration())
      declaration = first;
    if (!isNamespace(scope) || sourceOrder(declaration) <= sourceOrder(used))
      add(overload);
  }
  for (SgStatement *statement : statementsOf(scope))
    if (auto *other = isSgUsingDeclarationStatement(statement))
      if (!isNamespace(scope) || sourceOrder(other) < sourceOrder(used))
        for (SgSymbol *symbol : usedSymbols(other, name))
          add(symbol);
  for (auto *inner : inlineNamespaces(scope))
    if (sourceOrder(inner) < sourceOrder(used))
      for (SgSymbol *symbol : usedFunctions(used, namespaceScope(inner), name))
        add(symbol);
  removeHidden(result, scope);
  auto *definition = isSgClassDefinition(scope);
  if (definition != nullptr && result.empty())
    for (SgBaseClass *base : definition->get_inheritances())
      if (auto *base_definition =
              definitionOf(isSgClassDeclaration(base->get_base_class())))
        for (SgSymbol *symbol : usedFunctions(used, base_definition, name))
          add(symbol);
  return result;
}

std::vector<SgSymbol *> usedSymbols(SgUsingDeclarationStatement *used,
                                    const std::string &name) {
  std::vector<SgInitializedName *> names;
  if (auto *variable = used->get_initializedName())
    names.push_back(variable);
  auto *declaration = used->get_declaration();
  if (auto *variables = isSgVariableDeclaration(declaration)) {
    names = variables->get_variables();
    declaration = nullptr;
  }
  if (used->get_source_has_enum())
    if (auto *enumeration = definitionOf(isSgEnumDeclaration(declaration)))
      names = enumeration->get_enumerators();
  std::vector<SgSymbol *> result;
  for (auto *variable : names)
    if (variable->get_name() == name)
      result.push_back(variable->get_symbol_from_symbol_table());
  if (declaration != nullptr && !used->get_is_inheriting_constructor() &&
      !used->get_source_has_enum())
    if (auto *symbol = declaration->get_symbol_from_symbol_table())
      if (symbol->get_name() == name) {
        if (isSgFunctionDeclaration(declaration) != nullptr) {
          if (SgScopeStatement *scope = used->get_named_scope())
            result = usedFunctions(used, canonicalScope(scope), name);
          // The scope can also have it from the namespace of a using directive.
          if (std::find(result.begin(), result.end(), symbol) == result.end())
            for (SgSymbol *function : usedFunctions(
                     used, canonicalScope(declaration->get_scope()), name))
              if (std::find(result.begin(), result.end(), function) ==
                  result.end())
                result.push_back(function);
          return result;
        }
        result.push_back(symbol);
      }
  return result;
}

// The class that the symbol names, if it is an instance of a class template
// that the tree only declares, because nothing but directives uses its members
SgTemplateInstantiationDecl *declaredInstance(SgSymbol *symbol) {
  auto *type = isSgClassSymbol(symbol) != nullptr || isTypedef(symbol)
                   ? isSgClassType(Rose::AST::unspelledType(symbol->get_type()))
                   : nullptr;
  auto *instance = type != nullptr
                       ? isSgTemplateInstantiationDecl(type->get_declaration())
                       : nullptr;
  return instance != nullptr && definitionOf(instance) == nullptr ? instance
                                                                  : nullptr;
}

// The namespace, the class or the enumeration that the symbol names.  The
// template tells what the members of an unknown instance are.
SgNode *qualifierOf(SgSymbol *symbol) {
  if (auto *instance = declaredInstance(symbol))
    return definitionOf(instance->get_templateDeclaration());
  if (auto *name = isSgNamespaceSymbol(symbol))
    return namespaceScope(
        name->get_aliasDeclaration() != nullptr
            ? name->get_aliasDeclaration()->get_namespaceDeclaration()
            : name->get_declaration());
  if (auto *name = isSgClassSymbol(symbol))
    return definitionOf(name->get_declaration());
  if (auto *name = isSgEnumSymbol(symbol))
    return definitionOf(name->get_declaration());
  if (auto *name = isSgTypedefSymbol(symbol)) {
    SgType *type = Rose::AST::unspelledType(name->get_type());
    if (auto *type_of_class = isSgClassType(type))
      return definitionOf(
          isSgClassDeclaration(type_of_class->get_declaration()));
    if (auto *type_of_enum = isSgEnumType(type))
      return definitionOf(isSgEnumDeclaration(type_of_enum->get_declaration()));
  }
  return nullptr;
}

// The function that stands for all declarations of the same one
SgDeclarationStatement *canonicalFunction(SgFunctionDeclaration *function) {
  auto *first = function->get_firstNondefiningDeclaration();
  return first != nullptr ? first : function;
}

// Where the operators for operands of some types are declared, in addition to
// the names that are visible at the operator: in the namespaces of the types,
// and as friends in the classes.
class AssociatedEntities {
public:
  explicit AssociatedEntities(const std::vector<SgType *> &operands) {
    for (SgType *operand : operands)
      addType(operand);
  }

  const std::set<SgScopeStatement *> &namespaces() const { return namespaces_; }

  // Whether one of the classes declares the function as a friend. Friends of a
  // template's instance or of a class in a header have no place in the class.
  bool haveFriend(SgFunctionDeclaration *function) const {
    const auto has_no_place = [](SgDeclarationStatement *declaration) {
      return declaration != nullptr &&
             declaration->get_declarationModifier().isFriend() &&
             isSgAuxiliaryDeclarationList(declaration->get_parent()) != nullptr;
    };
    if (has_no_place(function) ||
        has_no_place(function->get_definingDeclaration()))
      return true;
    return std::any_of(
        classes_.begin(), classes_.end(), [function](auto *definition) {
          const std::vector<SgStatement *> members = statementsOf(definition);
          return std::any_of(
              members.begin(), members.end(), [function](SgStatement *member) {
                auto *other = isSgFunctionDeclaration(member);
                return other != nullptr &&
                       other->get_declarationModifier().isFriend() &&
                       canonicalFunction(other) == canonicalFunction(function);
              });
        });
  }

private:
  // Inline namespaces count as a part of the one around them.
  void addNamespace(SgScopeStatement *scope) {
    scope = canonicalScope(scope);
    if (!namespaces_.insert(scope).second)
      return;
    auto *definition = isSgNamespaceDefinitionStatement(scope);
    if (definition != nullptr &&
        definition->get_namespaceDeclaration()->get_isInlinedNamespace())
      addNamespace(definition->get_namespaceDeclaration()->get_scope());
    for (auto *inner : inlineNamespaces(scope))
      addNamespace(namespaceScope(inner));
  }

  void addNamespaceAround(SgDeclarationStatement *declaration) {
    SgScopeStatement *scope = declaration->get_scope();
    while (!isNamespace(scope))
      scope = scope->get_scope();
    addNamespace(scope);
  }

  // A class or an enumeration belongs to the class that it is a member of.
  void addMember(SgDeclarationStatement *declaration) {
    addNamespaceAround(declaration);
    if (auto *owner = isSgClassDefinition(declaration->get_scope()))
      classes_.insert(definitionOf(owner->get_declaration()));
  }

  void addBases(SgClassDefinition *definition) {
    if (definition == nullptr)
      return;
    for (SgBaseClass *base : definition->get_inheritances())
      if (auto *declaration = isSgClassDeclaration(base->get_base_class())) {
        addNamespaceAround(declaration);
        SgClassDefinition *base_definition = definitionOf(declaration);
        if (classes_.insert(base_definition).second)
          addBases(base_definition);
      }
  }

  void addType(SgType *type) {
    type = Rose::AST::unspelledType(Rose::AST::referencedType(type));
    if (!types_.insert(type).second)
      return;
    if (auto *pointer = isSgPointerType(type)) {
      if (auto *member = isSgPointerMemberType(pointer))
        addType(member->get_class_type());
      return addType(pointer->get_base_type());
    }
    if (auto *array = isSgArrayType(type))
      return addType(array->get_base_type());
    if (auto *function = isSgFunctionType(type)) {
      addType(function->get_return_type());
      for (SgType *parameter : function->get_arguments())
        addType(parameter);
      return;
    }
    auto *named = isSgNamedType(type);
    if (named == nullptr)
      return;
    SgDeclarationStatement *declaration = named->get_declaration();
    addMember(declaration);
    if (auto *instance = isSgTemplateInstantiationDecl(declaration))
      for (SgTemplateArgument *argument :
           instance->get_semanticTemplateArguments()) {
        if (argument->get_type() != nullptr)
          addType(argument->get_type());
        else if (argument->get_templateDeclaration() != nullptr)
          addMember(argument->get_templateDeclaration());
      }
    if (auto *definition = definitionOf(isSgClassDeclaration(declaration))) {
      classes_.insert(definition);
      addBases(definition);
    }
  }

  std::set<SgType *> types_;
  std::set<SgScopeStatement *> namespaces_;
  std::set<SgClassDefinition *> classes_;
};

// Empty if one of the symbols isn't a function
DirectiveNames::Functions
onlyFunctions(const std::vector<SgSymbol *> &symbols) {
  DirectiveNames::Functions result;
  for (SgSymbol *symbol : symbols) {
    auto *function = isSgFunctionSymbol(symbol);
    if (function == nullptr)
      return {};
    result.push_back(function);
  }
  return result;
}

bool hasDependentArguments(const DirectiveNames::Component &component) {
  return component.template_arguments != nullptr &&
         std::any_of(component.template_arguments->begin(),
                     component.template_arguments->end(),
                     Rose::AST::isDependentArgument);
}

bool isTemplate(SgSymbol *symbol) {
  return isSgTemplateClassSymbol(symbol) != nullptr ||
         isSgTemplateFunctionSymbol(symbol) != nullptr ||
         isSgTemplateMemberFunctionSymbol(symbol) != nullptr ||
         isSgTemplateVariableSymbol(symbol) != nullptr ||
         isSgTemplateTypedefSymbol(symbol) != nullptr;
}

// What the only symbol names, or null.  A dependent name that uses an alias
// template needs the type, too, which only an instance tells.
SgDeclarationStatement *declarationOf(const std::vector<SgSymbol *> &symbols) {
  if (symbols.size() != 1 ||
      isSgTemplateTypedefSymbol(symbols.front()) != nullptr)
    return nullptr;
  SgNode *declared = symbols.front()->get_symbol_basis();
  if (auto *variable = isSgInitializedName(declared))
    declared = variable->get_declaration();
  auto *declaration = isSgDeclarationStatement(declared);
  ROSE_ASSERT(declaration != nullptr);
  return declaration->get_firstNondefiningDeclaration() != nullptr
             ? declaration->get_firstNondefiningDeclaration()
             : declaration;
}

// The name of a class that depends on a template, or null
SgNonrealType *dependentNameOf(SgType *type) {
  type = Rose::AST::referencedType(type);
  while (type != nullptr && isSgNonrealType(type) == nullptr) {
    auto *modified = isSgModifierType(type);
    type = modified != nullptr ? modified->get_base_type()
                               : Rose::AST::spelledType(type);
  }
  return isSgNonrealType(type);
}

// The arguments that a class template has inside of itself: "Box<T, N>", or
// "Box<T *, 4>" in a partial specialization
SgTemplateArgumentPtrList ownArguments(SgTemplateClassDeclaration *record) {
  if (record->get_definingDeclaration() != nullptr)
    record = isSgTemplateClassDeclaration(record->get_definingDeclaration());
  SgTemplateArgumentPtrList arguments;
  for (SgTemplateArgument *argument :
       record->get_templateSpecializationArguments()) {
    arguments.push_back(SageInterface::deepCopy(argument));
    SageInterface::removeSourcePositions(arguments.back());
  }
  if (arguments.empty())
    for (SgTemplateParameter *parameter : record->get_templateParameters())
      arguments.push_back(SageBuilder::buildTemplateArgument(
          parameter, static_cast<int>(arguments.size())));
  return arguments;
}

// The parameter that is an argument by itself, or null
SgTemplateParameter *parameterOf(SgTemplateArgument *argument) {
  if (auto *type = isSgTemplateType(argument->get_type()))
    return type->get_template_parameter();
  auto *value = isSgTemplateParameterVal(argument->get_expression());
  return value != nullptr ? value->get_template_parameter() : nullptr;
}

// Whether the name means the class template itself
bool isNameOf(SgTemplateClassDeclaration *record, SgNonrealType *type) {
  auto *name = isSgNonrealDecl(type->get_declaration());
  auto *class_template =
      isSgTemplateClassDeclaration(name->get_templateDeclaration());
  if (class_template == nullptr ||
      primaryTemplate(class_template) != primaryTemplate(record))
    return false;
  const SgTemplateArgumentPtrList &arguments = name->get_tpl_args();
  if (!record->get_templateSpecializationArguments().empty())
    return SageInterface::templateArgumentListEquivalence(
        record->get_templateSpecializationArguments(), arguments);
  for (size_t index = 0; index < arguments.size(); ++index) {
    // Each declaration of the template has its own parameters.
    SgTemplateParameter *parameter = parameterOf(arguments[index]);
    auto *owner = parameter != nullptr
                      ? isSgTemplateClassDeclaration(parameter->get_parent())
                      : nullptr;
    if (owner == nullptr ||
        owner->get_firstNondefiningDeclaration() !=
            record->get_firstNondefiningDeclaration() ||
        owner->get_templateParameters()[index] != parameter)
      return false;
  }
  return true;
}

bool hasDependentBase(SgClassDefinition *definition) {
  const SgBaseClassPtrList &bases = definition->get_inheritances();
  return std::any_of(bases.begin(), bases.end(), [](SgBaseClass *base) {
    SgClassDeclaration *declaration = base->get_base_class();
    if (declaration == nullptr ||
        Rose::AST::isDependentType(declaration->get_type()))
      return true;
    SgClassDefinition *base_definition = definitionOf(declaration);
    return base_definition != nullptr && hasDependentBase(base_definition);
  });
}

SgTemplateArgumentPtrList
copyArguments(const DirectiveNames::Component &component) {
  SgTemplateArgumentPtrList copies;
  if (component.template_arguments != nullptr)
    for (SgTemplateArgument *argument : *component.template_arguments) {
      copies.push_back(SageInterface::deepCopy(argument));
    }
  return copies;
}

SgNode *requireQualifier(const std::vector<SgSymbol *> &symbols,
                         const std::string &name) {
  std::set<SgNode *> found;
  for (SgSymbol *symbol : symbols)
    found.insert(qualifierOf(symbol));
  found.erase(nullptr);
  if (found.size() != 1)
    fail("qualifier '" + name + "' has " +
         (found.empty() ? "no" : "more than one") +
         " exact namespace, class or enumeration");
  return *found.begin();
}

SgExpression *buildReference(const std::vector<SgSymbol *> &symbols,
                             const std::string &name, bool is_qualified) {
  if (symbols.size() != 1)
    fail("identifier '" + name + "' has " +
         (symbols.empty() ? "no" : "multiple") +
         " exact Sage value identities");
  SgSymbol *symbol = symbols.front();
  if (auto *variable = isSgVariableSymbol(symbol)) {
    SgType *type = variable->get_type();
    if (type == nullptr || isSgTypeUnknown(Rose::AST::unspelledType(
                               Rose::AST::referencedType(type))) != nullptr)
      fail("variable '" + name + "' has no exact Sage type");
    return SageBuilder::buildVarRefExp(variable);
  }
  if (auto *enumerator = isSgEnumFieldSymbol(symbol))
    return SageBuilder::buildEnumVal(enumerator);
  return buildFunctionReference(isSgFunctionSymbol(symbol), is_qualified);
}

bool isCalled(SgTemplateParameter *parameter, const std::string &name) {
  if (parameter->get_parameterType() == SgTemplateParameter::type_parameter) {
    auto *type = isSgTemplateType(parameter->get_type());
    return type != nullptr && type->get_name() == name;
  }
  SgInitializedName *declared = parameter->get_initializedName();
  return declared != nullptr && declared->get_name() == name;
}

// The instances of the class templates that have these arguments
std::vector<SgSymbol *>
instancesOf(const std::vector<SgSymbol *> &templates,
            const SgTemplateArgumentPtrList &arguments) {
  std::vector<SgSymbol *> result;
  for (SgSymbol *symbol : templates) {
    auto *class_template = isSgTemplateClassSymbol(symbol);
    if (class_template == nullptr)
      continue;
    for (SgClassSymbol *instance : instancesOf(
             isSgTemplateClassDeclaration(class_template->get_declaration()))) {
      const SgTemplateArgumentPtrList &own =
          isSgTemplateInstantiationDecl(instance->get_declaration())
              ->get_semanticTemplateArguments();
      if (std::equal(own.begin(), own.end(), arguments.begin(), arguments.end(),
                     isSameArgument))
        result.push_back(instance);
    }
  }
  return result;
}

const SgTemplateParameterPtrList &
templateParameters(SgFunctionDeclaration *function) {
  static const SgTemplateParameterPtrList none;
  if (auto *function_template = isSgTemplateFunctionDeclaration(function))
    return function_template->get_templateParameters();
  if (auto *member_template = isSgTemplateMemberFunctionDeclaration(function))
    return member_template->get_templateParameters();
  return none;
}

} // namespace

std::vector<SgStatement *> statementsOf(SgScopeStatement *scope) {
  std::vector<SgStatement *> result;
  const auto add = [&result](const auto &statements,
                             SgAuxiliaryDeclarationList *others) {
    result.insert(result.end(), statements.begin(), statements.end());
    if (others != nullptr)
      result.insert(result.end(), others->get_declarations().begin(),
                    others->get_declarations().end());
  };
  SgAuxiliaryDeclarationList *others = scope->get_auxiliary_declarations();
  if (auto *definition = isSgNamespaceDefinitionStatement(scope)) {
    ROSE_ASSERT(definition->get_previousNamespaceDefinition() == nullptr);
    for (; definition != nullptr;
         definition = definition->get_nextNamespaceDefinition())
      add(definition->get_declarations(),
          definition->get_auxiliary_declarations());
  } else if (auto *global = isSgGlobal(scope)) {
    add(global->get_declarations(), others);
  } else if (auto *block = isSgBasicBlock(scope)) {
    add(block->get_statements(), others);
  } else if (auto *definition = isSgClassDefinition(scope)) {
    add(definition->get_members(), others);
  }
  return result;
}

bool isSameArgument(SgTemplateArgument *first, SgTemplateArgument *second) {
  // "1 + 2" and "3" are the same argument.
  if (first->get_argumentType() == SgTemplateArgument::nontype_argument &&
      second->get_argumentType() == SgTemplateArgument::nontype_argument &&
      SageInterface::haveSameIntegralValue(first->get_expression(),
                                           second->get_expression()))
    return true;
  return SageInterface::templateArgumentEquivalence(first, second);
}

SgTemplateClassDeclaration *
primaryTemplate(SgTemplateClassDeclaration *record) {
  SgTemplateClassDeclaration *primary =
      record->get_specializedTemplateDeclaration();
  return isSgTemplateClassDeclaration((primary != nullptr ? primary : record)
                                          ->get_firstNondefiningDeclaration());
}

std::vector<SgClassSymbol *>
instancesOf(SgTemplateClassDeclaration *class_template) {
  std::vector<SgClassSymbol *> result;
  for (const auto &entry :
       *class_template->get_scope()->get_symbol_table()->get_table()) {
    auto *symbol = isSgClassSymbol(entry.second);
    auto *instance =
        symbol != nullptr
            ? isSgTemplateInstantiationDecl(symbol->get_declaration())
            : nullptr;
    if (instance != nullptr &&
        instance->get_templateDeclaration()
                ->get_firstNondefiningDeclaration() ==
            class_template->get_firstNondefiningDeclaration())
      result.push_back(symbol);
  }
  return result;
}

SgExpression *buildFunctionReference(SgFunctionSymbol *symbol,
                                     bool is_qualified) {
  SgExpression *function_template = nullptr;
  if (auto *function = isSgTemplateMemberFunctionSymbol(symbol))
    function_template = SageBuilder::buildTemplateMemberFunctionRefExp_nfi(
        function, false, is_qualified);
  else if (auto *function = isSgTemplateFunctionSymbol(symbol))
    function_template = SageBuilder::buildTemplateFunctionRefExp_nfi(function);
  if (function_template != nullptr) {
    SageInterface::setSourcePositionAsTransformation(function_template);
    return function_template;
  }
  if (auto *function = isSgMemberFunctionSymbol(symbol)) {
    const SgFunctionDeclaration *declaration = function->get_declaration();
    return SageBuilder::buildMemberFunctionRefExp(
        function,
        !is_qualified && declaration->get_functionModifier().isVirtual(),
        is_qualified);
  }
  return SageBuilder::buildFunctionRefExp(symbol);
}

DirectiveNames::DirectiveNames(SgNode *directive,
                               SgFunctionDeclaration *described)
    : directive_(directive), described_(described),
      source_order_(sourceOrder(directive)) {}

DirectiveNames DirectiveNames::within(SgDeclarationScope *scope) const {
  DirectiveNames result = *this;
  if (scope != nullptr)
    result.scopes_of_clauses_.push_back(scope);
  return result;
}

bool DirectiveNames::precedesDirective(SgNode *declaration) const {
  return source_order_ == 0 || sourceOrder(declaration) < source_order_;
}

// A name of a block or a namespace is visible behind its first declaration.
// The members of a class are visible everywhere in the bodies of its functions,
// and the parameters of a function in the directives before it.
bool DirectiveNames::isVisible(SgSymbol *symbol,
                               SgScopeStatement *scope) const {
  if (source_order_ == 0 || isSgClassDefinition(scope) != nullptr ||
      (!isNamespace(scope) && !SageInterface::isAncestor(scope, directive_)))
    return true;
  // Declarations that aren't written in the source precede everything.
  const auto is_declared = [this](const std::vector<SgNode *> &declarations) {
    bool is_written = false;
    for (SgNode *declaration : declarations) {
      if (declaration == nullptr || sourceOrder(declaration) == 0)
        continue;
      if (precedesDirective(declaration))
        return true;
      is_written = true;
    }
    return !is_written;
  };
  // Namespaces have aliases of the names in their later parts.
  if (auto *alias = isSgAliasSymbol(symbol))
    return is_declared(alias->get_causal_nodes()) &&
           isVisible(alias->get_base(), scope);
  std::vector<SgNode *> declarations;
  if (auto *variable = isSgInitializedName(symbol->get_symbol_basis())) {
    for (; variable != nullptr; variable = variable->get_prev_decl_item())
      declarations.push_back(variable);
  } else if (auto *declaration =
                 isSgDeclarationStatement(symbol->get_symbol_basis())) {
    SgDeclarationStatement *first =
        declaration->get_firstNondefiningDeclaration();
    declarations = {declaration, first, declaration->get_definingDeclaration()};
    // A declaration in a block says nothing about the namespace around it.
    if (first != nullptr && isSgFunctionDeclaration(first) != nullptr &&
        isSgBasicBlock(first->get_parent()) != nullptr) {
      declarations.clear();
      for (SgStatement *statement : statementsOf(scope))
        if (auto *function = isSgFunctionDeclaration(statement))
          if (canonicalFunction(function) == first)
            declarations.push_back(function);
      if (declarations.empty())
        return false;
    }
  }
  return is_declared(declarations) && !isHiddenFriend(symbol);
}

// Whether only classes declare the function, as their friend
bool DirectiveNames::isHiddenFriend(SgSymbol *symbol) const {
  auto *function_symbol = isSgFunctionSymbol(symbol);
  if (function_symbol == nullptr)
    return false;
  SgFunctionDeclaration *function = function_symbol->get_declaration();
  const auto is_friend = [](SgDeclarationStatement *declaration) {
    return declaration != nullptr &&
           declaration->get_declarationModifier().isFriend();
  };
  if (!is_friend(function) && !is_friend(function->get_definingDeclaration()))
    return false;
  const auto is_visible = [&](SgStatement *statement) {
    auto *other = isSgFunctionDeclaration(statement);
    return other != nullptr && !is_friend(other) && sourceOrder(other) != 0 &&
           precedesDirective(other) &&
           canonicalFunction(other) == canonicalFunction(function);
  };
  const std::vector<SgStatement *> statements =
      statementsOf(canonicalScope(function->get_scope()));
  return std::none_of(statements.begin(), statements.end(), is_visible);
}

std::vector<SgFunctionDeclaration *>
DirectiveNames::functionsOfBlock(SgScopeStatement *scope,
                                 const std::string &name) const {
  std::vector<SgFunctionDeclaration *> functions;
  if (isNamespace(scope) || isSgClassDefinition(scope) != nullptr)
    return functions;
  for (SgStatement *statement : statementsOf(scope))
    if (auto *function = isSgFunctionDeclaration(statement))
      if (function->get_name() == name && precedesDirective(function))
        functions.push_back(function);
  return functions;
}

DirectiveNames::Symbols DirectiveNames::namesInScope(SgScopeStatement *scope,
                                                     const std::string &name,
                                                     Kind kind) const {
  if (scope->get_symbol_table() == nullptr ||
      scope->get_symbol_table()->get_table() == nullptr)
    fail("a scope has no symbol table");
  Symbols result;
  const auto is_wanted = [kind](SgSymbol *symbol) {
    switch (kind) {
    case Kind::value:
      return isValue(symbol);
    case Kind::qualifier:
      return isSgNamespaceSymbol(symbol) != nullptr || isTag(symbol) ||
             isTypedef(symbol);
    case Kind::free_function:
      return isFreeFunction(symbol);
    case Kind::tag:
      return isTag(symbol);
    case Kind::value_or_type:
      // In C, a tag has no meaning without its keyword.
      return isValue(symbol) || isTypedef(symbol) ||
             (isTag(symbol) && SageInterface::is_Cxx_language());
    }
    ROSE_ABORT();
  };
  const auto add = [&result, &is_wanted](SgSymbol *symbol) {
    if (auto *alias = isSgAliasSymbol(symbol))
      symbol = alias->get_base();
    if (is_wanted(symbol) &&
        std::find(result.begin(), result.end(), symbol) == result.end())
      result.push_back(symbol);
  };
  const auto range =
      scope->get_symbol_table()->get_table()->equal_range(SgName(name));
  for (auto entry = range.first; entry != range.second; ++entry) {
    if (auto *enumerator = isSgEnumFieldSymbol(entry->second)) {
      auto *enumeration =
          isSgEnumDeclaration(enumerator->get_declaration()->get_declptr());
      if (enumeration != nullptr && enumeration->get_isScopedEnum())
        continue;
    }
    if (isVisible(entry->second, scope))
      add(entry->second);
  }
  // Only functions share their name with other declarations.
  if (!result.empty() && isSgFunctionSymbol(result.front()) == nullptr)
    return result;
  for (SgFunctionDeclaration *function : functionsOfBlock(scope, name))
    add(canonicalFunction(function)->get_symbol_from_symbol_table());
  for (SgStatement *statement : statementsOf(scope)) {
    if (auto *alias = isSgNamespaceAliasDeclarationStatement(statement)) {
      if (alias->get_name() == name && precedesDirective(alias))
        add(alias->get_namespaceDeclaration()->get_symbol_from_symbol_table());
    } else if (auto *used = isSgUsingDeclarationStatement(statement)) {
      if (isSgClassDefinition(scope) != nullptr || precedesDirective(used))
        for (SgSymbol *symbol : usedSymbols(used, name))
          add(symbol);
    }
  }
  for (auto *inner : inlineNamespaces(scope))
    if (precedesDirective(inner))
      for (SgSymbol *symbol : namesInScope(namespaceScope(inner), name, kind))
        add(symbol);
  removeHidden(result, scope);
  return result;
}

// Adds the names in the class, or else those in its base classes. The class is
// a part of `virtual_base`, if that isn't null.
void DirectiveNames::addNamesInClass(SgClassDefinition *definition,
                                     SgClassDefinition *virtual_base,
                                     const std::string &name, Kind kind,
                                     std::vector<Member> &result) const {
  Symbols symbols = namesInScope(definition, name, kind);
  // A class contains its own name.
  SgClassDeclaration *declaration = definition->get_declaration();
  if (symbols.empty() && kind != Kind::value && declaration->get_name() == name)
    symbols.push_back(declaration->get_symbol_from_symbol_table());
  for (SgSymbol *symbol : symbols)
    result.push_back({symbol, definition, virtual_base});
  if (!symbols.empty())
    return;
  for (SgBaseClass *base : definition->get_inheritances()) {
    // Nothing is known about a base class that depends on a template parameter.
    SgClassDefinition *base_definition =
        definitionOf(isSgClassDeclaration(base->get_base_class()));
    if (base_definition != nullptr)
      addNamesInClass(base_definition,
                      base->get_baseClassModifier()->isVirtual()
                          ? base_definition
                          : virtual_base,
                      name, kind, result);
  }
}

std::vector<DirectiveNames::Member>
DirectiveNames::membersOfClass(SgClassDefinition *definition,
                               const std::string &name, Kind kind) const {
  std::vector<Member> members;
  addNamesInClass(definition, nullptr, name, kind, members);
  std::vector<Member> result;
  for (const Member &member : members) {
    // A class hides the names of its virtual bases also for the other classes
    // that share them.
    const bool is_hidden =
        member.virtual_base != nullptr &&
        std::any_of(members.begin(), members.end(), [&](const Member &other) {
          return hasVirtualBase(other.definition, member.virtual_base);
        });
    if (!is_hidden &&
        std::none_of(result.begin(), result.end(), [&](const Member &other) {
          return other.symbol == member.symbol;
        }))
      result.push_back(member);
  }
  return result;
}

DirectiveNames::Symbols
DirectiveNames::namesInClass(SgClassDefinition *definition,
                             const std::string &name, Kind kind) const {
  Symbols result;
  for (const Member &member : membersOfClass(definition, name, kind))
    result.push_back(member.symbol);
  return result;
}

// The namespaces whose names are visible in the scope, too: those of using
// directives, unnamed and inline ones
DirectiveNames::Namespaces
DirectiveNames::nominatedNamespaces(SgScopeStatement *scope) const {
  Namespaces result;
  if (isSgClassDefinition(scope) != nullptr)
    return result;
  for (SgStatement *statement : statementsOf(scope)) {
    SgNamespaceDeclarationStatement *nominated = nullptr;
    if (auto *directive = isSgUsingDirectiveStatement(statement)) {
      nominated = directive->get_namespaceDeclaration();
    } else if (auto *declaration =
                   isSgNamespaceDeclarationStatement(statement)) {
      if (declaration->get_isUnnamedNamespace() ||
          declaration->get_isInlinedNamespace())
        nominated = declaration;
    }
    if (nominated == nullptr || !precedesDirective(statement))
      continue;
    auto *definition = namespaceScope(nominated);
    if (std::find(result.begin(), result.end(), definition) == result.end())
      result.push_back(definition);
  }
  return result;
}

// The names that "::" finds in the namespace
DirectiveNames::Symbols
DirectiveNames::namesInNamespace(SgScopeStatement *scope,
                                 const std::string &name, Kind kind,
                                 Namespaces &visited) const {
  Symbols result = namesInScope(scope, name, kind);
  if (!result.empty())
    return result;
  for (auto *nominated : nominatedNamespaces(scope)) {
    if (std::find(visited.begin(), visited.end(), nominated) != visited.end())
      continue;
    visited.push_back(nominated);
    for (SgSymbol *symbol : namesInNamespace(nominated, name, kind, visited))
      if (std::find(result.begin(), result.end(), symbol) == result.end())
        result.push_back(symbol);
  }
  return result;
}

DirectiveNames::Symbols
DirectiveNames::namesInQualifier(SgNode *qualifier, const std::string &name,
                                 Kind kind) const {
  if (auto *definition = isSgClassDefinition(qualifier))
    return namesInClass(definition, name, kind);
  if (auto *scope = isSgScopeStatement(qualifier)) {
    Namespaces visited;
    return namesInNamespace(scope, name, kind, visited);
  }
  Symbols result;
  if (kind == Kind::value)
    for (auto *enumerator : isSgEnumDeclaration(qualifier)->get_enumerators())
      if (enumerator->get_name() == name)
        result.push_back(enumerator->get_symbol_from_symbol_table());
  return result;
}

// The parameters of a template are visible right outside of the scope that the
// template defines.
DirectiveNames::Found DirectiveNames::namesAtDirective(const std::string &name,
                                                       Kind kind) const {
  // The headers that a member definition outside of its classes repeats
  SgTemplateParameterListPtrList class_headers;
  // The names of these appear in the innermost namespace around both them and
  // the using directive.
  Namespaces nominated;
  const auto nominate = [&](SgScopeStatement *scope) {
    for (auto *definition : nominatedNamespaces(scope))
      if (std::find(nominated.begin(), nominated.end(), definition) ==
          nominated.end())
        nominated.push_back(definition);
  };
  SgTemplateParameterPtrList parameters;
  const auto enter = [&](SgFunctionDeclaration *function) {
    class_headers = function->get_sourceSpelledTemplateHeaders();
    parameters = templateParameters(function);
  };
  Found found;
  for (auto clause = scopes_of_clauses_.rbegin();
       clause != scopes_of_clauses_.rend(); ++clause) {
    found.symbols = namesInScope(*clause, name, kind);
    if (!found.symbols.empty())
      return found;
  }
  const auto finds_template_parameter = [&] {
    for (size_t index = 0; index < parameters.size(); ++index)
      if (isCalled(parameters[index], name))
        found = {{}, parameters[index], static_cast<int>(index)};
    return found.parameter != nullptr;
  };
  SgScopeStatement *scope = SageInterface::getScope(directive_);
  if (described_ != nullptr) {
    if (kind == Kind::value || kind == Kind::value_or_type)
      for (SgInitializedName *parameter : described_->get_args())
        if (parameter->get_name() == name)
          return {{parameter->get_symbol_from_symbol_table()}, nullptr, 0};
    enter(described_);
    if (finds_template_parameter())
      return found;
    if (isSgMemberFunctionDeclaration(described_) != nullptr)
      scope = described_->get_scope();
  }
  for (;; scope = scope->get_scope()) {
    ROSE_ASSERT(scope != nullptr);
    scope = canonicalScope(scope);
    auto *class_definition = isSgClassDefinition(scope);
    Symbols &result = found.symbols;
    if (class_definition == nullptr) {
      result = namesInScope(scope, name, kind);
      found.block = functionsOfBlock(scope, name).empty() ? nullptr : scope;
    } else if (kind != Kind::free_function)
      result = namesInClass(class_definition, name, kind);
    nominate(scope);
    // The directives in a nominated namespace count as if they were here.
    for (size_t index = 0; index < nominated.size(); ++index)
      nominate(nominated[index]);
    if (isNamespace(scope))
      for (auto *definition : nominated)
        if (isAround(scope, definition))
          for (SgSymbol *symbol : namesInScope(definition, name, kind))
            if (std::find(result.begin(), result.end(), symbol) == result.end())
              result.push_back(symbol);
    if (!result.empty() || isSgGlobal(scope) != nullptr)
      return found;

    parameters.clear();
    if (auto *function = isSgFunctionDefinition(scope)) {
      enter(function->get_declaration());
    } else if (auto *class_template = isSgTemplateClassDefinition(scope)) {
      if (class_headers.empty()) {
        parameters =
            isSgTemplateClassDeclaration(class_template->get_declaration())
                ->get_templateParameters();
      } else {
        parameters = class_headers.back()->get_args();
        class_headers.pop_back();
      }
    }
    if (finds_template_parameter())
      return found;
  }
}

DirectiveNames::Found
DirectiveNames::find(const std::vector<Component> &components, bool global,
                     Kind kind) const {
  ROSE_ASSERT(!components.empty());
  SgNode *qualifier =
      global ? SageInterface::getGlobalScope(directive_) : nullptr;
  bool is_known = true;
  for (size_t index = 0;; ++index) {
    const std::string &name = components[index].name;
    const bool is_last = index + 1 == components.size();
    const Kind kind_here = is_last ? kind : Kind::qualifier;
    Found found;
    if (qualifier != nullptr)
      found.symbols = namesInQualifier(qualifier, name, kind_here);
    else
      found = namesAtDirective(name, kind_here);
    const bool is_template =
        std::any_of(found.symbols.begin(), found.symbols.end(), isTemplate);
    if (is_template && hasDependentArguments(components[index])) {
      found.is_dependent = true;
      if (!is_last)
        found.symbols.clear();
      return found;
    }
    if (components[index].template_arguments != nullptr) {
      Symbols instances =
          instancesOf(found.symbols, *components[index].template_arguments);
      // The tree has no instance that the program uses only in directives.
      if (instances.empty() && is_template)
        is_known = false;
      else
        found.symbols = std::move(instances);
    }
    if (!is_last && std::any_of(found.symbols.begin(), found.symbols.end(),
                                declaredInstance))
      is_known = false;
    found.is_dependent = !is_known;
    if (is_last)
      return found;
    if (found.parameter != nullptr) {
      found.is_dependent = true;
      return found;
    }
    if (!is_known &&
        std::none_of(found.symbols.begin(), found.symbols.end(), qualifierOf)) {
      found.symbols.clear();
      return found;
    }
    qualifier = requireQualifier(found.symbols, name);
  }
}

SgExpression *
DirectiveNames::buildValue(const std::vector<Component> &components,
                           bool global) const {
  const Found found = find(components, global, Kind::value);
  if (found.is_dependent)
    return buildDependentName(components, global);
  if (found.parameter != nullptr) {
    if (found.parameter->get_parameterType() !=
        SgTemplateParameter::nontype_parameter)
      fail("'" + components.back().name + "' is a type");
    return SageBuilder::buildTemplateParameterVal(found.parameter_position,
                                                  found.parameter);
  }
  return buildReference(found.symbols, components.back().name,
                        global || components.size() > 1);
}

SgNonrealType *
DirectiveNames::buildDependentType(const std::vector<Component> &components,
                                   bool global) const {
  SgGlobal *global_scope = SageInterface::getGlobalScope(directive_);
  SgScopeStatement *scope =
      global ? global_scope : SageInterface::getScope(directive_);
  // What the parts mean, until one of them depends on a template
  SgNode *qualifier = global ? global_scope : nullptr;
  bool is_known = true;
  for (size_t index = 0;; ++index) {
    const Component &component = components[index];
    const bool is_last = index + 1 == components.size();
    const bool has_known_qualifier = is_known;
    SgTemplateParameter *parameter = nullptr;
    int parameter_position = 0;
    SgDeclarationStatement *declared = nullptr;
    if (is_known && (!is_last || component.template_arguments != nullptr)) {
      const Kind kind = is_last ? Kind::value_or_type : Kind::qualifier;
      Found found;
      if (qualifier != nullptr)
        found.symbols = namesInQualifier(qualifier, component.name, kind);
      else
        found = namesAtDirective(component.name, kind);
      parameter = found.parameter;
      parameter_position = found.parameter_position;
      if (parameter != nullptr) {
        scope = SageBuilder::getOrCreateNonrealDeclarationScope(
            isSgDeclarationStatement(parameter->get_parent()));
        is_known = false;
      } else if (component.template_arguments != nullptr) {
        declared = declarationOf(found.symbols);
        is_known = false;
      } else if (std::any_of(found.symbols.begin(), found.symbols.end(),
                             declaredInstance)) {
        declared = declarationOf(found.symbols);
        is_known = false;
      } else {
        qualifier = requireQualifier(found.symbols, component.name);
        if (index == 0 && isNamespace(isSgScopeStatement(qualifier)))
          scope = global_scope;
      }
    }
    const SgTemplateArgumentPtrList arguments = copyArguments(component);
    for (SgTemplateArgument *argument : arguments)
      SageInterface::removeSourcePositions(argument);
    if (component.template_arguments != nullptr && declared == nullptr)
      declared =
          SageBuilder::buildSemanticNonrealType(component.name, scope, nullptr)
              ->get_declaration();
    SgNonrealType *type = SageBuilder::buildSemanticNonrealType(
        component.name, scope,
        component.template_arguments != nullptr ? &arguments : nullptr,
        declared);
    auto *declaration = isSgNonrealDecl(type->get_declaration());
    if (parameter != nullptr) {
      declaration->set_is_template_param(true);
      declaration->set_template_parameter_position(parameter_position);
      declaration->set_template_parameter_depth(
          isSgTemplateType(parameter->get_type())
              ->get_template_parameter_depth());
    }
    if (has_known_qualifier)
      declaration->set_suppress_typename(true);
    if (component.has_template_keyword)
      declaration->set_has_template_keyword(true);
    if (is_last) {
      declaration->set_has_global_qualifier(global);
      return type;
    }
    scope = declaration->get_nonreal_decl_scope();
  }
}

SgExpression *
DirectiveNames::buildDependentName(const std::vector<Component> &components,
                                   bool global) const {
  SgNonrealType *type = buildDependentType(components, global);
  auto *symbol = isSgNonrealSymbol(
      type->get_declaration()->get_symbol_from_symbol_table());
  if (symbol == nullptr)
    fail("'" + components.back().name + "' has no symbol");
  SgNonrealRefExp *reference = SageBuilder::buildNonrealRefExp_nfi(symbol);
  SageInterface::setOneSourcePositionForTransformation(reference);
  if (components.back().template_arguments != nullptr) {
    reference->get_templateArguments() = copyArguments(components.back());
    SageBuilder::setTemplateArgumentParents(reference);
    reference->set_explicit_template_argument_list(true);
  }
  // The qualifier has the names of the scopes around the declaration. A leading
  // "::" adds the global scope and the scope for its dependent names.
  reference->set_explicit_name_qualification_length(
      static_cast<int>(components.size()) - 1 + (global ? 2 : 0));
  return reference;
}

SgType *DirectiveNames::findType(const std::vector<Component> &components,
                                 bool global, bool is_tag) const {
  const Found found =
      find(components, global, is_tag ? Kind::tag : Kind::value_or_type);
  // Without "typename", a name behind a dependent one is a value.
  if (found.is_dependent)
    return found.symbols.empty() || std::any_of(found.symbols.begin(),
                                                found.symbols.end(), isValue)
               ? nullptr
               : buildDependentType(components, global);
  if (found.parameter != nullptr)
    return found.parameter->get_parameterType() ==
                   SgTemplateParameter::type_parameter
               ? found.parameter->get_type()
               : nullptr;
  // A variable or a function hides a class of the same scope.
  if (std::any_of(found.symbols.begin(), found.symbols.end(), isValue))
    return nullptr;
  SgType *result = nullptr;
  for (SgSymbol *symbol : found.symbols) {
    SgType *type = symbol->get_type();
    if (result != nullptr &&
        Rose::AST::unspelledType(result) != Rose::AST::unspelledType(type))
      fail("'" + components.back().name + "' names more than one type");
    // "typedef struct T {} T" gives the type two names.
    if (result == nullptr || isTypedef(symbol))
      result = type;
  }
  return result;
}

SgExpression *DirectiveNames::buildMember(SgClassDefinition *definition,
                                          const std::string &name) const {
  return buildReference(namesInClass(definition, name, Kind::value), name,
                        false);
}

std::vector<DirectiveNames::OperatorFunction>
DirectiveNames::operatorFunctions(const std::string &name,
                                  const std::vector<SgType *> &operands) const {
  std::vector<OperatorFunction> result;
  const auto add = [&result](SgSymbol *symbol, SgClassDefinition *definition) {
    auto *function = isSgFunctionSymbol(symbol);
    if (function != nullptr &&
        std::none_of(result.begin(), result.end(),
                     [function](const OperatorFunction &other) {
                       return other.symbol == function;
                     }))
      result.push_back({function, definition});
  };
  if (auto *object = isSgClassType(operands.front()))
    if (auto *definition =
            definitionOf(isSgClassDeclaration(object->get_declaration())))
      for (const Member &member : membersOfClass(definition, name, Kind::value))
        add(member.symbol, member.definition);
  for (SgSymbol *symbol : namesAtDirective(name, Kind::free_function).symbols)
    add(symbol, nullptr);
  for (SgSymbol *symbol : functionsOfArguments(name, operands))
    add(symbol, nullptr);
  return result;
}

DirectiveNames::Symbols DirectiveNames::functionsOfArguments(
    const std::string &name, const std::vector<SgType *> &arguments) const {
  Symbols functions;
  const AssociatedEntities entities(arguments);
  for (SgScopeStatement *scope : entities.namespaces()) {
    for (SgSymbol *symbol : namesInScope(scope, name, Kind::free_function))
      functions.push_back(symbol);
    const auto range =
        scope->get_symbol_table()->get_table()->equal_range(SgName(name));
    for (auto entry = range.first; entry != range.second; ++entry) {
      auto *function = isSgFunctionSymbol(entry->second);
      if (function != nullptr && isHiddenFriend(function) &&
          entities.haveFriend(function->get_declaration()))
        functions.push_back(function);
    }
  }
  return functions;
}

DirectiveNames::CalledFunctions
DirectiveNames::calledFunctions(const std::vector<Component> &components,
                                bool global,
                                const std::vector<SgType *> &arguments) const {
  if (components.back().template_arguments != nullptr)
    return {};
  const Found found = find(components, global, Kind::value);
  if (found.parameter != nullptr || found.is_dependent)
    return {};
  Symbols symbols = found.symbols;
  // A variable, a member function or a function that a block declares hides the
  // functions of the namespaces.
  const bool is_hiding =
      found.block != nullptr ||
      std::any_of(symbols.begin(), symbols.end(),
                  [](SgSymbol *symbol) { return !isFreeFunction(symbol); });
  if (!global && components.size() == 1 && !is_hiding &&
      SageInterface::is_Cxx_language())
    for (SgSymbol *symbol :
         functionsOfArguments(components.front().name, arguments))
      if (std::find(symbols.begin(), symbols.end(), symbol) == symbols.end())
        symbols.push_back(symbol);
  return {onlyFunctions(symbols), found.block};
}

bool DirectiveNames::isGivenByDeclaration(
    SgFunctionDeclaration *declared, SgScopeStatement *block,
    const std::function<bool(SgFunctionDeclaration *)> &isGivenBy) const {
  const SgDeclarationStatement *first = canonicalFunction(declared);
  const auto isGivenIn = [this, first, &isGivenBy](SgScopeStatement *scope) {
    const std::vector<SgStatement *> statements = statementsOf(scope);
    return std::any_of(statements.begin(), statements.end(),
                       [this, first, &isGivenBy](SgStatement *statement) {
                         auto *function = isSgFunctionDeclaration(statement);
                         return function != nullptr &&
                                canonicalFunction(function) == first &&
                                precedesDirective(function) &&
                                isGivenBy(function);
                       });
  };
  if (block != nullptr)
    return isGivenIn(block);
  if (isSgBasicBlock(declared->get_parent()) == nullptr && isGivenBy(declared))
    return true;
  // The namespaces around it can have definitions with a qualified name.
  for (SgScopeStatement *scope = declared->get_scope();;
       scope = scope->get_scope()) {
    scope = canonicalScope(scope);
    if (isGivenIn(scope))
      return true;
    if (isSgGlobal(scope) != nullptr)
      return false;
  }
}

bool DirectiveNames::hasDefaultArgument(SgFunctionDeclaration *declared,
                                        size_t parameter,
                                        SgScopeStatement *block) const {
  return isGivenByDeclaration(
      declared, block, [parameter](SgFunctionDeclaration *function) {
        const SgInitializedName *name = function->get_args()[parameter];
        return name->get_initializer() != nullptr ||
               name->get_default_argument_available();
      });
}

bool DirectiveNames::hasDefaultTemplateArgument(SgFunctionDeclaration *declared,
                                                size_t parameter) const {
  return isGivenByDeclaration(
      declared, nullptr, [parameter](SgFunctionDeclaration *function) {
        const SgTemplateParameter *declared_parameter =
            SageBuilder::getTemplateParameterList(function)->at(parameter);
        return declared_parameter->get_defaultTypeParameter() != nullptr ||
               declared_parameter->get_defaultExpressionParameter() !=
                   nullptr ||
               declared_parameter->get_defaultTemplateArgument() != nullptr;
      });
}

SgType *DirectiveNames::defaultTemplateType(SgFunctionDeclaration *declared,
                                            size_t parameter) const {
  SgType *type = nullptr;
  isGivenByDeclaration(declared, nullptr,
                       [parameter, &type](SgFunctionDeclaration *function) {
                         type = SageBuilder::getTemplateParameterList(function)
                                    ->at(parameter)
                                    ->get_defaultTypeParameter();
                         return type != nullptr;
                       });
  return type;
}

bool DirectiveNames::isDependentCall(
    const std::vector<Component> &components, bool global,
    const std::vector<SgType *> &arguments) const {
  if (!SageInterface::is_Cxx_language() ||
      (!hasDependentArguments(components.back()) &&
       std::none_of(arguments.begin(), arguments.end(),
                    Rose::AST::isDependentType)))
    return false;
  const Found found = find(components, global, Kind::value);
  if (found.is_dependent)
    return true;
  // The types of an instance can bring more functions.
  if (found.parameter != nullptr || found.block != nullptr ||
      !std::all_of(found.symbols.begin(), found.symbols.end(), isFreeFunction))
    return false;
  if (!global && components.size() == 1)
    return true;
  return found.symbols.size() > 1 ||
         (found.symbols.size() == 1 &&
          isFunctionTemplate(
              isSgFunctionSymbol(found.symbols.front())->get_declaration()));
}

SgType *DirectiveNames::objectType(SgType *type) const {
  if (auto *modified = isSgModifierType(type)) {
    SgType *base = objectType(modified->get_base_type());
    return base == modified->get_base_type()
               ? type
               : SageBuilder::buildModifierType(base,
                                                modified->get_typeModifier());
  }
  auto *name = isSgNonrealType(type);
  if (name == nullptr) {
    SgType *spelled = Rose::AST::spelledType(type);
    return spelled != nullptr ? objectType(spelled) : type;
  }
  SgFunctionDeclaration *user = function();
  for (auto *scope = user != nullptr ? isSgClassDefinition(user->get_scope())
                                     : nullptr;
       scope != nullptr;
       scope = isSgClassDefinition(scope->get_declaration()->get_scope())) {
    auto *record = isSgTemplateClassDeclaration(scope->get_declaration());
    if (record != nullptr && isNameOf(record, name))
      return record->get_type();
  }
  return type;
}

bool DirectiveNames::isDependentMember(SgType *object,
                                       const std::string &name) const {
  if (!DirectiveExpressionTypes::isDependentValue(object))
    return false;
  if (dependentNameOf(object) != nullptr)
    return true;
  auto *class_type = isSgClassType(DirectiveExpressionTypes::valueType(object));
  SgClassDefinition *definition =
      class_type != nullptr
          ? definitionOf(isSgClassDeclaration(class_type->get_declaration()))
          : nullptr;
  return definition == nullptr ||
         (namesInClass(definition, name, Kind::value).empty() &&
          hasDependentBase(definition));
}

DirectiveNames::Functions
DirectiveNames::memberFunctions(SgClassDefinition *definition,
                                const std::string &name) const {
  return onlyFunctions(namesInClass(definition, name, Kind::value));
}

bool DirectiveNames::isRewriteTarget(const OperatorFunction &equality,
                                     SgType *operand) const {
  const std::string name = "operator!=";
  SgFunctionDeclaration *function = equality.symbol->get_declaration();
  Symbols inequalities;
  if (equality.definition != nullptr)
    inequalities = namesInClass(definitionOf(isSgClassDeclaration(
                                    isSgClassType(operand)->get_declaration())),
                                name, Kind::value);
  else
    inequalities = namesInScope(canonicalScope(function->get_scope()), name,
                                Kind::free_function);
  // The compilers don't look at the qualifiers of member functions here.
  return std::none_of(
      inequalities.begin(), inequalities.end(), [function](SgSymbol *symbol) {
        auto *other = isSgFunctionSymbol(symbol);
        return other != nullptr &&
               haveSameParameters(function, other->get_declaration());
      });
}

SgFunctionDeclaration *DirectiveNames::function() const {
  SgFunctionDeclaration *function =
      described_ != nullptr
          ? described_
          : SageInterface::getEnclosingFunctionDeclaration(directive_, true);
  // A lambda has the object of the function around it.
  while (function != nullptr && SageInterface::isLambdaFunction(function))
    function = SageInterface::getEnclosingFunctionDeclaration(function, false);
  return function;
}

std::optional<DirectiveNames::Object> DirectiveNames::object() const {
  auto *member = isSgMemberFunctionDeclaration(function());
  SgClassDeclaration *declaration =
      member != nullptr
          ? isSgClassDeclaration(member->get_associatedClassDeclaration())
          : nullptr;
  SgSymbol *symbol = nullptr;
  if (declaration != nullptr) {
    for (SgDeclarationStatement *candidate :
         {declaration->get_definingDeclaration(),
          static_cast<SgDeclarationStatement *>(declaration),
          declaration->get_firstNondefiningDeclaration()}) {
      if (candidate != nullptr && symbol == nullptr)
        symbol = candidate->get_symbol_from_symbol_table();
    }
  }
  SgMemberFunctionType *type =
      member != nullptr ? isSgMemberFunctionType(member->get_type()) : nullptr;
  if (symbol == nullptr || type == nullptr)
    return std::nullopt;
  SgType *object_type = symbol->get_type();
  if (type->isConstFunc() || type->isVolatileFunc() || type->isRestrictFunc()) {
    SgTypeModifier modifier;
    if (type->isConstFunc())
      modifier.get_constVolatileModifier().setConst();
    if (type->isVolatileFunc())
      modifier.get_constVolatileModifier().setVolatile();
    if (type->isRestrictFunc())
      modifier.setRestrict();
    object_type = SageBuilder::buildModifierType(object_type, modifier);
  }
  return Object{symbol, object_type};
}

SgExpression *DirectiveNames::buildThis() const {
  const std::optional<Object> found = object();
  if (!found)
    fail("'this' is outside of the member functions of a class");
  SgSymbol *symbol = found->class_symbol;
  SgType *type = found->type;
  auto *class_symbol = isSgClassSymbol(symbol);
  if (auto *record =
          class_symbol != nullptr
              ? isSgTemplateClassDeclaration(class_symbol->get_declaration())
              : nullptr) {
    // The object of a class template has a name such as "Box<T>" as its type.
    const SgTemplateArgumentPtrList arguments = ownArguments(record);
    SgTemplateClassDeclaration *primary = primaryTemplate(record);
    SgType *name = SageBuilder::buildSemanticNonrealType(
        primary->get_templateName(), primary->get_scope(), &arguments, primary);
    symbol = isSgNonrealType(name)
                 ->get_declaration()
                 ->get_symbol_from_symbol_table();
    auto *modified = isSgModifierType(type);
    type =
        modified != nullptr
            ? SageBuilder::buildModifierType(name, modified->get_typeModifier())
            : name;
  }
  return SageBuilder::buildThisExp(symbol, SgPointerType::createType(type));
}
