// Outlined functions can have a file of their own on the host, which starts as
// a copy of the source file.
//
// Variables and functions with internal linkage then exist twice.  That is
// right for the values of constants, and for functions without storage of
// their own, which compilers can inline.  Everything else has to stay one
// object: the source file keeps the definition, and gives it external linkage
// under a symbol of its own.
//
// The unnamed namespaces of the source file get a name.  Their members are then
// the same in both files, and the linker keeps one of each, as for all others.
//
// Other files include the headers of the source file, too, so what these have
// can't change.  The source file passes the addresses of such objects:
//   extern void *const count_rex_1f = (void *)&count;
// Outlined functions use `*(int *)count_rex_1f`.

#include "omp_lowering.h"

#include "sage3basic.h"

#include "Outliner.hh"
#include "sageBuilder.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace SageInterface;

namespace {

bool isArray(SgExpression *expression) {
  return isSgArrayType(expression->get_type()->stripType(
             SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_MODIFIER_TYPE)) !=
         nullptr;
}

// Whether an expression needs the address of a variable, as &x and array + 1
// do, and not only a value in it: x, array[i], x.member, sizeof(x)
bool usesAddress(SgVarRefExp *reference) {
  SgExpression *object = reference;
  while (true) {
    SgExpression *use = isSgExpression(object->get_parent());
    while (isSgCastExp(use) != nullptr &&
           isSgCastExp(use)->get_cast_type() == SgCastExp::e_implicit_cast)
      use = isSgExpression(use->get_parent());
    const bool is_part =
        isSgDotExp(use) != nullptr ||
        (isArray(object) &&
         (isSgPntrArrRefExp(use) != nullptr || isSgPointerDerefExp(use)));
    if (!is_part)
      return isSgAddressOfOp(use) != nullptr ||
             (isArray(object) && isSgSizeOfOp(use) == nullptr);
    object = use;
  }
}

// The function that an expression names
SgFunctionDeclaration *namedFunction(SgNode *expression) {
  if (auto *reference = isSgFunctionRefExp(expression))
    return reference->get_symbol()->get_declaration();
  if (auto *reference = isSgTemplateFunctionRefExp(expression))
    return reference->get_semantic_function_declaration();
  if (auto *reference = isSgNonrealRefExp(expression))
    return reference->get_resolved_function_declaration();
  return nullptr;
}

// The instance of a variable template that an expression names: count<int>
SgTemplateVariableDeclaration *namedVariableInstance(SgNode *expression) {
  auto *reference = isSgNonrealRefExp(expression);
  SgNonrealDecl *name = reference != nullptr
                            ? reference->get_symbol()->get_declaration()
                            : nullptr;
  return name != nullptr
             ? isSgTemplateVariableDeclaration(name->get_templateDeclaration())
             : nullptr;
}

// The member function or constructor that an expression calls or names
SgFunctionDeclaration *namedMember(SgNode *expression) {
  if (auto *reference = isSgMemberFunctionRefExp(expression))
    return reference->get_symbol()->get_declaration();
  if (auto *reference = isSgTemplateMemberFunctionRefExp(expression))
    return reference->get_symbol()->get_declaration();
  if (auto *object = isSgConstructorInitializer(expression))
    return object->get_declaration();
  return nullptr;
}

// The member of object.member or object->member
bool isMemberOfObject(SgNode *expression) {
  auto *access = isSgBinaryOp(expression->get_parent());
  return (isSgDotExp(access) != nullptr || isSgArrowExp(access) != nullptr) &&
         access->get_rhs_operand() == expression;
}

bool isCalled(SgNode *reference) {
  if (isMemberOfObject(reference))
    reference = reference->get_parent();
  auto *call = getEnclosingNode<SgFunctionCallExp>(reference);
  return call != nullptr &&
         OmpSupport::withoutConversions(call->get_function()) == reference;
}

// Whether an expression needs the identity of a function: next, &hidden::get.
// Virtual functions have only a position in a table.
bool namesIdentity(SgNode *expression) {
  if (isSgConstructorInitializer(expression) != nullptr)
    return false;
  SgFunctionDeclaration *function = namedFunction(expression);
  if (function == nullptr)
    function = namedMember(expression);
  return function != nullptr && !isCalled(expression) &&
         !function->get_functionModifier().isVirtual();
}

// An instance of a template can only have a constant as its argument:
//   apply<next>()
bool isTemplateArgument(SgNode *expression) {
  for (SgNode *node = expression; isSgExpression(node) != nullptr;
       node = node->get_parent())
    if (isSgTemplateArgument(node->get_parent()) != nullptr)
      return true;
  return false;
}

// Whether strings are the value of a constant: const char name[] = "x";
bool isText(SgInitializedName *constant) {
  SgType *type = Rose::AST::unspelledType(constant->get_type());
  while (auto *array = isSgArrayType(type))
    type = Rose::AST::unspelledType(array->get_base_type());
  return isScalarType(type) && !isPointerType(type);
}

// The code of a function: its statements, and the initializers in front of
// those of a constructor
std::vector<SgNode *> treesOf(SgFunctionDeclaration *function) {
  std::vector<SgNode *> trees{function->get_definition()};
  if (auto *member = isSgMemberFunctionDeclaration(function))
    if (member->get_CtorInitializerList() != nullptr)
      trees.push_back(member->get_CtorInitializerList());
  return trees;
}

Rose_STL_Container<SgNode *> nodesOf(SgFunctionDeclaration *function,
                                     VariantT variant) {
  Rose_STL_Container<SgNode *> nodes;
  for (SgNode *tree : treesOf(function)) {
    const Rose_STL_Container<SgNode *> found =
        NodeQuery::querySubTree(tree, variant);
    nodes.insert(nodes.end(), found.begin(), found.end());
  }
  return nodes;
}

// Whether a function has types of its own, which its copy has once more:
//   static int get() { struct local {}; ... typeid(local) ... }
bool hasTypes(SgFunctionDeclaration *function) {
  return is_Cxx_language() &&
         (!nodesOf(function, V_SgClassDeclaration).empty() ||
          !nodesOf(function, V_SgEnumDeclaration).empty() ||
          !nodesOf(function, V_SgLambdaExp).empty());
}

// static int count; thread_local int count;
bool outlivesFunction(SgVariableDeclaration *declaration) {
  return isStatic(declaration) ||
         OmpSupport::isThreadLocal(declaration->get_variables().front());
}

// Whether calls share an object or its initialization:
//   static int count; static const int id = make();
bool hasStorage(const Rose_STL_Container<SgNode *> &declarations) {
  return std::any_of(
      declarations.begin(), declarations.end(), [](SgNode *node) {
        auto *declaration = isSgVariableDeclaration(node);
        if (!outlivesFunction(declaration))
          return false;
        const SgInitializedNamePtrList &variables =
            declaration->get_variables();
        return std::any_of(variables.begin(), variables.end(),
                           [](SgInitializedName *variable) {
                             return !OmpSupport::isConstant(variable) ||
                                    variable->get_needs_code_at_run_time();
                           });
      });
}

bool hasStorage(SgLambdaExp *lambda) {
  return hasStorage(NodeQuery::querySubTree(lambda->get_lambda_function(),
                                            V_SgVariableDeclaration));
}

// Whether the value of a constant can lead to an object or a function
bool leadsToObject(SgInitializedName *constant,
                   std::set<SgInitializedName *> &visited) {
  SgInitializer *value = constant->get_initializer();
  if (value == nullptr || !visited.insert(constant).second)
    return false;
  const Rose_STL_Container<SgNode *> nodes =
      NodeQuery::querySubTree(value, V_SgExpression);
  const bool is_text = isText(constant);
  return std::any_of(nodes.begin(), nodes.end(), [&](SgNode *node) {
    if (auto *reference = isSgVarRefExp(node)) {
      SgInitializedName *used = reference->get_symbol()->get_declaration();
      return usesAddress(reference) ||
             (OmpSupport::isConstant(used) && leadsToObject(used, visited));
    }
    // int (*const table[])() = {[] { return 1; }};
    if (auto *lambda = isSgLambdaExp(node))
      return hasStorage(lambda) || Rose::AST::resolvedClassType(
                                       constant->get_type(), false) == nullptr;
    return (isSgStringVal(node) != nullptr && !is_text) ||
           isSgCompoundLiteralExp(node) != nullptr || namesIdentity(node);
  });
}

// Whether the use of a variable can tell its object from a copy
bool needsObject(SgVarRefExp *reference) {
  SgInitializedName *variable = reference->get_symbol()->get_declaration();
  std::set<SgInitializedName *> visited;
  return !OmpSupport::isConstant(variable) || usesAddress(reference) ||
         leadsToObject(variable, visited) ||
         (is_Cxx_language() && variable->get_needs_code_at_run_time());
}

// Something of the source file that another file can't use
SgVariableDeclaration *getVariableDeclaration(SgInitializedName *variable) {
  return isSgVariableDeclaration(variable->get_declaration());
}

bool isInNamespace(SgNode *node) {
  return isSgGlobal(node) != nullptr ||
         isSgNamespaceDefinitionStatement(node) != nullptr;
}

// An object with static storage that no other file can name
bool hasInternalLinkage(SgInitializedName *variable) {
  SgVariableDeclaration *declaration = getVariableDeclaration(variable);
  if (declaration == nullptr || !OmpSupport::hasInternalLinkage(declaration))
    return false;
  // struct counter { static int first; };  int counter::first = 1;
  SgScopeStatement *scope = variable->get_scope();
  return isInNamespace(scope) ||
         (isSgClassDefinition(scope) != nullptr &&
          (isStatic(declaration) ||
           isInNamespace(getScope(declaration->get_parent()))));
}

// Whether a compiler makes the function from a template
bool isInstance(SgFunctionDeclaration *function) {
  return (isSgTemplateInstantiationFunctionDecl(function) != nullptr ||
          isSgTemplateInstantiationMemberFunctionDecl(function) != nullptr) &&
         !function->isSpecialization();
}

SgDeclarationStatement *templateOf(SgDeclarationStatement *instance) {
  if (auto *object = isSgTemplateInstantiationDecl(instance))
    return object->get_templateDeclaration();
  if (auto *function = isSgTemplateInstantiationFunctionDecl(instance))
    return function->get_templateDeclaration();
  if (auto *member = isSgTemplateInstantiationMemberFunctionDecl(instance))
    return member->get_templateDeclaration();
  return nullptr;
}

// The symbol of a static in this source file, which no other file can have
std::string uniqueSymbol(const SgSourceFile *source, const SgName &name,
                         const SgName &full_name,
                         const std::string &separator = ".") {
  std::uint64_t hash = 0xcbf29ce484222325u;
  for (unsigned char c :
       source->get_file_info()->get_filenameString() + full_name.getString())
    hash = (hash ^ c) * 0x100000001b3u;
  // operator+ and next<int> can't be parts of a name.
  const std::string &text = name.getString();
  const auto end = std::find_if(text.begin(), text.end(), [](unsigned char c) {
    return c < 0x80 && std::isalnum(c) == 0 && c != '_' && c != '$';
  });
  std::ostringstream symbol;
  symbol << std::string(text.begin(), end) << separator << "rex" << separator
         << std::hex << hash;
  return symbol.str();
}

bool namesOneOf(const Rose_STL_Container<SgNode *> &references,
                const std::set<SgInitializedName *> &variables) {
  return std::any_of(
      references.begin(), references.end(), [&variables](SgNode *node) {
        return variables.count(
                   isSgVarRefExp(node)->get_symbol()->get_declaration()) != 0;
      });
}

// The expressions that make an instance of a template different from others
std::vector<SgExpression *>
argumentsOf(const SgDeclarationStatement *instance) {
  std::vector<SgExpression *> expressions;
  const auto add = [&expressions](const SgTemplateArgumentPtrList &list) {
    for (const SgTemplateArgument *argument : list)
      if (argument->get_expression() != nullptr)
        expressions.push_back(argument->get_expression());
  };
  if (auto *type = isSgTemplateInstantiationDecl(instance))
    add(type->get_semanticTemplateArguments());
  else if (auto *function = isSgTemplateInstantiationFunctionDecl(instance))
    add(function->get_deducedTemplateArguments());
  else if (auto *member = isSgTemplateInstantiationMemberFunctionDecl(instance))
    add(member->get_deducedTemplateArguments());
  return expressions;
}

// Whether only this file has the text around the members of a namespace.  A
// union without a name that isn't static needs an unnamed namespace.
bool canHaveName(SgNamespaceDeclarationStatement *part, SgSourceFile *file) {
  const int physical_file = file->get_file_info()->get_physical_file_id();
  for (const SgNamespaceSourceFragment *text :
       {part->get_opening_source_fragment(),
        part->get_closing_source_fragment()})
    if (text == nullptr ||
        text->get_file_info()->get_physical_file_id() != physical_file)
      return false;
  const SgDeclarationStatementPtrList &members =
      part->get_definition()->get_declarations();
  return part->get_opening_introducer_source_fragment() == nullptr &&
         std::none_of(
             members.begin(), members.end(),
             [](SgDeclarationStatement *member) {
               auto *variable = isSgVariableDeclaration(member);
               return variable != nullptr &&
                      variable->get_variables().front()->get_name().is_null();
             });
}

class SharedStatics {
public:
  SharedStatics(SgSourceFile *source, SgSourceFile *outlined,
                const std::map<SgNode *, SgNode *> &originals, bool is_hidden)
      : source(source), outlined(outlined), originals(originals),
        is_hidden(is_hidden) {}

  void find(const std::vector<SgFunctionDeclaration *> &functions) {
    regions.insert(functions.begin(), functions.end());
    for (SgFunctionDeclaration *function : functions)
      visit(function);
    if (!is_Cxx_language())
      return;
    // Both files define the inline functions and the templates of C++, and
    // programs can use either one.
    for (SgNode *node :
         NodeQuery::querySubTree(outlined, V_SgFunctionDeclaration)) {
      auto *function = isSgFunctionDeclaration(node);
      if (!isInFile(function, outlined))
        continue;
      for (SgInitializedName *parameter : function->get_args())
        if (parameter->get_initializer() != nullptr)
          visitUses(parameter->get_initializer(), codeOf(function));
      if (!OmpSupport::hasInternalLinkage(function) &&
          function->get_definition() != nullptr &&
          definition(function) == function)
        visit(function);
    }
    for (SgNode *node :
         NodeQuery::querySubTree(outlined, V_SgVariableDeclaration))
      if (isInFile(isSgVariableDeclaration(node), outlined))
        for (SgInitializedName *variable :
             isSgVariableDeclaration(node)->get_variables())
          if (variable->get_initializer() != nullptr)
            visitInitializer(variable);
    // holder<next>::count
    for (SgNode *node :
         NodeQuery::querySubTree(outlined, V_SgDeclarationStatement))
      for (SgExpression *argument : argumentsOf(isSgDeclarationStatement(node)))
        visitUses(argument, Code::constant);
    keepCodeInSource();
    reportObjectsOfHeaders();
  }

  void share() {
    // Another file with outlined functions got its copy from a source file that
    // already shares its objects.
    for (SgInitializedName *variable : variables)
      ROSE_ASSERT(
          hasInternalLinkage(isSgInitializedName(originals.at(variable))));
    for (SgFunctionDeclaration *function : functions)
      ROSE_ASSERT(OmpSupport::hasInternalLinkage(
          isSgFunctionDeclaration(originals.at(function))));
    for (SgInitializedName *variable : variables)
      shareVariable(variable);
    for (SgFunctionDeclaration *function : functions)
      shareFunction(function);
    for (const auto &[copy, uses] : addresses)
      passAddress(copy, uses);
    for (SgVariableDeclaration *declaration : different)
      OmpSupport::removeDefinition(declaration);
  }

private:
  static bool isInFile(const SgLocatedNode *node, const SgSourceFile *file) {
    return node->get_file_info()->get_physical_file_id() ==
           file->get_file_info()->get_physical_file_id();
  }

  // The definition that the copy has.  One that became a declaration is still
  // known.
  SgFunctionDeclaration *definition(SgFunctionDeclaration *function) const {
    SgDeclarationStatement *first = function->get_firstNondefiningDeclaration();
    auto *result = isSgFunctionDeclaration(
        (first != nullptr ? first : function)->get_definingDeclaration());
    return result != nullptr && result->get_definition() != nullptr &&
                   (isInstance(result) || !isInFile(result, outlined) ||
                    isSgAuxiliaryDeclarationList(result->get_parent()) ==
                        nullptr)
               ? result
               : nullptr;
  }

  bool canShare(SgDeclarationStatement *declaration, SgNode *identity) const {
    // Other files include the headers of the source file, too.
    return isInFile(declaration, outlined) &&
           isInFile(isSgLocatedNode(originals.at(identity)), source) &&
           !OmpSupport::isInUnnamedNamespace(declaration) &&
           // Names with C linkage can't have a tag.
           (!is_Cxx_language() || declaration->get_linkage() != "C") &&
           isSgTemplateVariableDeclaration(declaration) == nullptr &&
           isSgTemplateFunctionDeclaration(declaration) == nullptr &&
           isSgTemplateInstantiationFunctionDecl(declaration) == nullptr;
  }

  // Whether the source file can pass the address of an object
  static bool hasAddress(SgInitializedName *variable) {
    SgType *type = variable->get_type();
    // int &x = find();
    if (Rose::AST::referencedType(type) != type &&
        variable->get_needs_code_at_run_time())
      return false;
    // template <typename T> T counter<T>::first = 1;
    for (SgNode *scope = variable->get_scope(); scope != nullptr;
         scope = scope->get_parent())
      if (isSgTemplateClassDefinition(scope) != nullptr)
        return false;
    return !OmpSupport::isThreadLocal(variable) &&
           OmpSupport::getUnnamedType(type) == nullptr &&
           isSgTemplateVariableDeclaration(variable->get_declaration()) ==
               nullptr;
  }

  // Only the source file's own code can change, except in constants.  Compilers
  // make instances from its templates.
  enum class Code { own, instance, constant, header };

  Code codeOf(SgDeclarationStatement *declaration) const {
    SgDeclarationStatement *written = templateOf(declaration);
    if (written == nullptr)
      written = declaration;
    else if (written->get_definingDeclaration() != nullptr)
      written = written->get_definingDeclaration();
    if (!isInFile(written, outlined))
      return Code::header;
    return OmpSupport::hasAuxiliaryOwner(declaration) ? Code::instance
                                                      : Code::own;
  }

  // Follow everything that the outlined functions use.
  void visit(SgFunctionDeclaration *function) {
    if (!visited.insert(function).second)
      return;
    if (isSgMemberFunctionDeclaration(function) != nullptr &&
        OmpSupport::hasInternalLinkage(function) &&
        stateOf(function) == State::storage)
      failUnsharedStatic(function, function->get_name());
    if (codeOf(function) == Code::header)
      for (SgInitializedName *parameter : function->get_args())
        if (parameter->get_initializer() != nullptr)
          visitUses(parameter->get_initializer(), Code::header);
    if (auto *pattern = isSgFunctionDeclaration(templateOf(function)))
      if ((pattern = definition(pattern)) != nullptr)
        visit(pattern);
    for (SgNode *tree : treesOf(function))
      visitUses(tree, codeOf(function));
  }

  // Both files have the initializers of members, and define the inline
  // variables and the templates.
  void visitInitializer(SgInitializedName *variable) {
    SgVariableDeclaration *declaration = getVariableDeclaration(variable);
    SgNode *owner = declaration->get_parent();
    if (isSgDeclarationGroupStatement(owner) != nullptr)
      owner = owner->get_parent();
    if (isSgClassDefinition(owner) != nullptr && !isStatic(declaration)) {
      visitUses(variable->get_initializer(),
                OmpSupport::hasAuxiliaryOwner(declaration) ? Code::instance
                                                           : Code::own);
    } else if (isSharedByLinker(variable) ||
               isSgTemplateVariableDeclaration(declaration) != nullptr) {
      if (!OmpSupport::isConstant(variable) || !hasOtherValue(variable))
        visitUses(variable->get_initializer(), Code::constant);
      else if (isInNamespace(variable->get_scope()) &&
               !OmpSupport::hasAuxiliaryOwner(declaration) &&
               isSgTemplateVariableDeclaration(declaration) == nullptr)
        different.push_back(declaration);
    }
  }

  // Constructors run the initializers of members, and refer to the virtual
  // functions.
  void visitClass(SgType *type) {
    SgClassType *object = Rose::AST::resolvedClassType(type, true);
    if (object == nullptr)
      return;
    auto *declaration = isSgClassDeclaration(
        object->get_declaration()->get_definingDeclaration());
    if (declaration == nullptr || !visited.insert(declaration).second)
      return;
    const Code code = codeOf(declaration);
    SgClassDefinition *definition = declaration->get_definition();
    for (SgBaseClass *base : definition->get_inheritances())
      if (base->get_base_class() != nullptr)
        visitClass(base->get_base_class()->get_type());
    // The tree has them in different lists.
    for (SgNode *node :
         NodeQuery::querySubTree(definition, V_SgDeclarationStatement)) {
      auto *member = isSgDeclarationStatement(node);
      if (member->get_scope() != definition)
        continue;
      if (auto *variable = isSgVariableDeclaration(member)) {
        if (!isStatic(variable)) {
          visitClass(variable->get_variables().front()->get_type());
          if (variable->get_variables().front()->get_initializer() != nullptr)
            visitUses(variable->get_variables().front()->get_initializer(),
                      code);
        }
      } else if (auto *function = isSgMemberFunctionDeclaration(member)) {
        if ((function->get_specialFunctionModifier().isDestructor() ||
             function->get_functionModifier().isVirtual()) &&
            this->definition(function) != nullptr)
          visit(this->definition(function));
      }
    }
  }

  void visitUses(SgNode *tree, Code code) {
    for (SgNode *node : NodeQuery::querySubTree(tree, V_SgVarRefExp)) {
      auto *reference = isSgVarRefExp(node);
      SgInitializedName *variable = reference->get_symbol()->get_declaration();
      const bool is_constant = OmpSupport::isConstant(variable);
      const bool is_internal = hasInternalLinkage(variable);
      // inline constexpr auto callback = function_of_header;
      if (!is_internal && !(isSharedByLinker(variable) && is_constant &&
                            !usesAddress(reference) && hasOtherValue(variable)))
        continue;
      SgVariableDeclaration *declaration = getVariableDeclaration(variable);
      const bool needs_object = !is_internal || needsObject(reference);
      if (needs_object && is_internal && canShare(declaration, variable))
        addVariable(variable);
      else if (needs_object && code == Code::own && hasAddress(variable) &&
               !isMemberOfObject(reference))
        addresses[variable].insert(reference);
      else if (needs_object && code == Code::instance && hasAddress(variable))
        continue; // The use in the template changes.
      else if (!is_constant ||
               (needs_object && code != Code::header && code != Code::constant))
        failUnsharedStatic(declaration, variable->get_name());
      else {
        // Functions usually need the values of their arguments.
        if (is_internal && usesAddress(reference) &&
            isSgExprListExp(reference->get_parent()) == nullptr)
          reportAddress(variable, variable->get_name());
        if (visited.insert(variable).second && variable->get_initializer())
          visitUses(variable->get_initializer(), isInFile(declaration, outlined)
                                                     ? Code::constant
                                                     : Code::header);
      }
    }
    for (SgNode *node : NodeQuery::querySubTree(tree, V_SgNonrealRefExp)) {
      SgTemplateVariableDeclaration *instance = namedVariableInstance(node);
      if (instance == nullptr)
        continue;
      SgVariableDeclaration *pattern = isSgVariableDeclaration(
          instance->get_specializedTemplateDeclaration());
      if (pattern == nullptr)
        pattern = instance;
      SgInitializedName *variable = instance->get_variables().front();
      if (OmpSupport::isConstant(variable)
              ? code == Code::own && hasOtherValue(variable)
              : code != Code::instance &&
                    OmpSupport::hasInternalLinkage(pattern))
        failUnsharedStatic(pattern, variable->get_name());
    }
    if (is_Cxx_language())
      for (SgNode *node : NodeQuery::querySubTree(tree, V_SgInitializedName))
        visitClass(isSgInitializedName(node)->get_type());
    for (SgNode *node : NodeQuery::querySubTree(tree, V_SgExpression)) {
      requireOneTypeInformation(isSgExpression(node));
      if (SgFunctionDeclaration *member = namedMember(node)) {
        if (isSgConstructorInitializer(node) != nullptr)
          visitClass(isSgConstructorInitializer(node)->get_type());
        if ((member = definition(member)) == nullptr)
          continue;
        if (namesIdentity(node) && OmpSupport::hasInternalLinkage(member)) {
          if (code == Code::own)
            failUnsharedStatic(member, member->get_name());
          reportAddress(member, member->get_name());
        }
        visit(member);
        continue;
      }
      SgFunctionDeclaration *function = namedFunction(node);
      if (function == nullptr || (function = definition(function)) == nullptr)
        continue;
      // static int next(int n = [] { static int last; return ++last; }());
      for (SgInitializedName *parameter : function->get_args())
        if (parameter->get_initializer() != nullptr)
          for (SgNode *lambda : NodeQuery::querySubTree(
                   parameter->get_initializer(), V_SgLambdaExp))
            if (hasStorage(isSgLambdaExp(lambda)))
              failUnsharedStatic(function, function->get_name());
      if (OmpSupport::hasInternalLinkage(function) &&
          regions.count(function) == 0) {
        const State state = stateOf(function);
        const bool is_different = state != State::none || !isCalled(node);
        if (is_different && canShare(function, function)) {
          functions.insert(function);
          // Both files define it.
          if (function->get_is_constexpr())
            visit(function);
          continue;
        }
        if (is_different && code == Code::own && !isMemberOfObject(node) &&
            !isTemplateArgument(node) &&
            !function->get_specialFunctionModifier().isOperator()) {
          addresses[function].insert(isSgExpression(node));
          continue;
        }
        if (code == Code::own
                ? is_different
                : state == State::storage && code != Code::instance)
          failUnsharedStatic(function, function->get_name());
        // The use in a template changes.
        if (namesIdentity(node) && code != Code::instance)
          reportAddress(function, function->get_name());
      }
      visit(function);
    }
  }

  [[noreturn]] void failUnsharedStatic(SgDeclarationStatement *declaration,
                                       const SgName &name) const {
    // The copy can have the code of a header, too.
    SgLocatedNode *object = declaration;
    if (auto *variable = isSgVariableDeclaration(declaration))
      object = variable->get_variables().front();
    const auto original = originals.find(object);
    failUnshared(original != originals.end() ? isSgLocatedNode(original->second)
                                             : object,
                 name);
  }

  [[noreturn]] void failUnshared(SgLocatedNode *place,
                                 const SgName &name) const {
    const Sg_File_Info *position = place->get_file_info();
    std::cerr << "REX_OUTLINER_UNSUPPORTED[static-object]: "
              << (isInFile(place, outlined) ? source->getFileName()
                                            : position->get_physical_filename())
              << ":" << position->get_physical_line() << ": '"
              << name.getString()
              << "' belongs to one file only, so a function in a separate file "
                 "can't use it"
              << std::endl;
    ROSE_ABORT();
  }

  // A function or a constant of a header is another one in the separate file,
  // which includes the header, too.  The code of the header can't change.
  void reportAddress(SgLocatedNode *declaration, const SgName &name) {
    const Sg_File_Info *position = declaration->get_file_info();
    if (reported.insert(declaration).second)
      std::cerr << "Warning: " << position->get_physical_filename() << ":"
                << position->get_physical_line()
                << ": a separate file includes this header, too, so '"
                << name.getString() << "' has another address there"
                << std::endl;
  }

  // Each file has its own type information for the classes of unnamed
  // namespaces, and some compilers compare the addresses.
  void requireOneTypeInformation(SgExpression *expression) const {
    SgType *type = nullptr;
    if (auto *cast = isSgCastExp(expression)) {
      if (cast->cast_type() == SgCastExp::e_dynamic_cast)
        type = cast->get_type();
    } else if (auto *information = isSgTypeIdOp(expression)) {
      type = information->get_operand_expr() != nullptr
                 ? information->get_operand_expr()->get_type()
                 : information->get_operand_type();
    }
    if (type == nullptr)
      return;
    SgClassType *object = Rose::AST::resolvedClassType(type, true);
    if (object != nullptr &&
        OmpSupport::isInUnnamedNamespace(object->get_declaration()))
      failUnshared(expression, object->get_name());
  }

  // Programs run the constructors, the destructors and the initializers of the
  // source file once.  The copy only declares these variables.
  void keepCodeInSource() {
    std::vector<SgVariableDeclaration *> defined;
    for (SgVariableDeclaration *declaration : different)
      declared.insert(declaration->get_variables().front());
    for (SgNode *node :
         NodeQuery::querySubTree(outlined, V_SgVariableDeclaration)) {
      auto *declaration = isSgVariableDeclaration(node);
      if (isInFile(declaration, outlined) && !isExtern(declaration) &&
          isSgTemplateVariableDeclaration(declaration) == nullptr &&
          !OmpSupport::hasAuxiliaryOwner(declaration) &&
          hasInternalLinkage(declaration->get_variables().front()))
        defined.push_back(declaration);
    }
    for (bool found = true; found;) {
      found = false;
      for (SgVariableDeclaration *declaration : defined) {
        SgInitializedName *variable = declaration->get_variables().front();
        if (variables.count(variable) != 0 || declared.count(variable) != 0 ||
            (!variable->get_needs_code_at_run_time() &&
             (variable->get_initializer() == nullptr ||
              !namesOneOf(NodeQuery::querySubTree(variable->get_initializer(),
                                                  V_SgVarRefExp),
                          declared))))
          continue;
        found = true;
        if (canShare(declaration, variable) &&
            OmpSupport::getUnnamedType(variable->get_type()) == nullptr)
          addVariable(variable);
        else
          for (; variable != nullptr; variable = variable->get_prev_decl_item())
            declared.insert(variable);
      }
    }
    // Some compilers keep static functions that nothing calls.
    for (SgFunctionDeclaration *function :
         generateFunctionDefinitionsList(outlined))
      if (visited.count(function) == 0 && isInFile(function, outlined) &&
          OmpSupport::hasInternalLinkage(function) &&
          definition(function) == function && !isInstance(function) &&
          isSgTemplateFunctionDeclaration(function) == nullptr &&
          namesOneOf(nodesOf(function, V_SgVarRefExp), declared)) {
        Outliner::forgetCaptures(function);
        replaceFunctionDefinitionWithDeclaration(function);
      }
    for (SgVariableDeclaration *declaration : defined)
      if (declared.count(declaration->get_variables().front()) != 0)
        OmpSupport::removeDefinition(declaration);
  }

  // The separate file includes the program's headers, too, so it creates their
  // static objects once more.  Objects of libraries don't affect the program.
  void reportObjectsOfHeaders() const {
    const SgStringList &paths =
        outlined->get_frontendSystemIncludeOwnershipPathList();
    const std::set<std::string> system(paths.begin(), paths.end());
    const auto isOfProgram = [&system](const SgLocatedNode *node) {
      return node != nullptr &&
             node->get_file_info()->get_physical_file_id() >= 0 &&
             system.count(node->get_file_info()->get_physical_filename()) == 0;
    };
    for (SgNode *node :
         NodeQuery::querySubTree(outlined, V_SgVariableDeclaration)) {
      auto *declaration = isSgVariableDeclaration(node);
      SgInitializedName *variable = declaration->get_variables().front();
      if (isInFile(declaration, outlined) || !isOfProgram(declaration) ||
          !hasInternalLinkage(variable) ||
          !variable->get_needs_code_at_run_time())
        continue;
      SgClassType *type =
          Rose::AST::resolvedClassType(variable->get_type(), true);
      bool runs_program = type != nullptr &&
                          isOfProgram(isSgLocatedNode(type->get_declaration()));
      if (variable->get_initializer() != nullptr)
        for (SgNode *used : NodeQuery::querySubTree(variable->get_initializer(),
                                                    V_SgExpression)) {
          SgFunctionDeclaration *function = namedFunction(used);
          if (function == nullptr)
            function = namedMember(used);
          runs_program = runs_program || isOfProgram(function);
        }
      if (runs_program)
        std::cerr << "Warning: "
                  << declaration->get_file_info()->get_physical_filename()
                  << ":" << declaration->get_file_info()->get_physical_line()
                  << ": a separate file includes this header, too, so the "
                     "program creates another object '"
                  << variable->get_name().getString() << "'" << std::endl;
    }
  }

  // What makes the copy of a function different: static variables that have to
  // be one object, types of its own, or that a function of a header names
  // another function or constant of it
  enum class State { none, identity, storage };

  // Regions of the function are functions by now.
  State stateOf(SgFunctionDeclaration *function) {
    const auto known = states.emplace(function, State::none);
    if (!known.second)
      return known.first->second;
    bool has_storage = hasStorage(nodesOf(function, V_SgVariableDeclaration));
    State result = hasTypes(function) ? State::identity : State::none;
    const bool is_in_header = codeOf(function) == Code::header;
    for (SgNode *node : nodesOf(function, V_SgVarRefExp)) {
      auto *reference = isSgVarRefExp(node);
      SgInitializedName *variable = reference->get_symbol()->get_declaration();
      SgVariableDeclaration *declaration = getVariableDeclaration(variable);
      has_storage = has_storage ||
                    (declaration != nullptr && outlivesFunction(declaration) &&
                     getEnclosingFunctionDefinition(declaration) != nullptr &&
                     needsObject(reference)) ||
                    (is_in_header && hasInternalLinkage(variable) &&
                     !OmpSupport::isConstant(variable));
      if (is_in_header && hasInternalLinkage(variable) &&
          needsObject(reference))
        result = State::identity;
    }
    if (has_storage)
      result = State::storage;
    for (SgNode *node : nodesOf(function, V_SgExpression)) {
      SgFunctionDeclaration *used = namedFunction(node);
      if (used == nullptr || (used = definition(used)) == nullptr)
        continue;
      const bool is_copied =
          is_in_header && OmpSupport::hasInternalLinkage(used);
      if (is_copied && namesIdentity(node))
        result = std::max(result, State::identity);
      if (result != State::storage && (regions.count(used) != 0 || is_copied))
        result = std::max(result, stateOf(used));
    }
    states[function] = result;
    return result;
  }

  // Whether both files define a constant, so that constant expressions can use
  // its value
  bool isInline(SgInitializedName *copy) {
    return is_Cxx_language() && OmpSupport::isConstant(copy) &&
           !copy->get_needs_code_at_run_time() && !hasOtherValue(copy);
  }

  // Whether both files define a variable, and the linker keeps one
  static bool isSharedByLinker(SgInitializedName *variable) {
    SgVariableDeclaration *declaration = getVariableDeclaration(variable);
    return is_Cxx_language() && declaration != nullptr &&
           (isInNamespace(variable->get_scope()) ||
            isSgClassDefinition(variable->get_scope()) != nullptr) &&
           !hasInternalLinkage(variable) &&
           variable->get_initializer() != nullptr;
  }

  // Whether a constant leads to an object or a function that each file has for
  // itself:
  //   static const entry entries[] = {{"one", &count_of_header}};
  bool hasOtherValue(SgInitializedName *constant) {
    const auto known = other_values.emplace(constant, false);
    if (!known.second || constant->get_initializer() == nullptr)
      return known.first->second;
    // Before C++17, static members can have a value, but no address.
    const bool has_address =
        isInNamespace(constant->get_scope()) ||
        getVariableDeclaration(constant)->get_inline_kind() !=
            SgVariableDeclaration::inline_kind::none;
    std::set<SgFunctionDeclaration *> called;
    return other_values[constant] =
               leadsToOther(constant->get_initializer(),
                            has_address && !isText(constant), called);
  }

  bool leadsToOther(SgNode *tree, bool points_to_text,
                    std::set<SgFunctionDeclaration *> &called) {
    const Rose_STL_Container<SgNode *> nodes =
        NodeQuery::querySubTree(tree, V_SgExpression);
    return std::any_of(nodes.begin(), nodes.end(), [&](SgNode *node) {
      if (isSgStringVal(node) != nullptr)
        return points_to_text;
      if (auto *reference = isSgVarRefExp(node)) {
        SgInitializedName *variable =
            reference->get_symbol()->get_declaration();
        if (!hasInternalLinkage(variable))
          return isSharedByLinker(variable) && !usesAddress(reference) &&
                 OmpSupport::isConstant(variable) && hasOtherValue(variable);
        return needsObject(reference) &&
               !(canShare(getVariableDeclaration(variable), variable) &&
                 (usesAddress(reference) || isInline(variable)));
      }
      SgFunctionDeclaration *function = namedFunction(node);
      if (function == nullptr)
        function = namedMember(node);
      if (function == nullptr || (function = definition(function)) == nullptr)
        return false;
      if (namesIdentity(node))
        return OmpSupport::hasInternalLinkage(function) &&
               !canShare(function, function);
      const std::vector<SgNode *> trees = treesOf(function);
      return called.insert(function).second &&
             std::any_of(trees.begin(), trees.end(), [&](SgNode *code) {
               return leadsToOther(code, points_to_text, called);
             });
    });
  }

  // The variables of one declaration share its storage class.
  void addVariable(SgInitializedName *variable) {
    if (!variables.insert(variable).second)
      return;
    if (isInline(variable) && variable->get_initializer() != nullptr)
      visitUses(variable->get_initializer(), Code::constant);
    if (SgDeclarationGroupStatement *group =
            OmpSupport::getVariableGroup(getVariableDeclaration(variable)))
      for (SgDeclarationStatement *member : group->get_declarations())
        for (SgInitializedName *other :
             isSgVariableDeclaration(member)->get_variables())
          addVariable(other);
  }

  void makeExternal(SgDeclarationStatement *declaration) const {
    SgDeclarationModifier &modifier = declaration->get_declarationModifier();
    // extern int counter;  in a block names the static variable, too.
    if (modifier.get_storageModifier().isStatic())
      modifier.get_storageModifier().setDefault();
    if (is_hidden)
      modifier.set_gnu_attribute_visibility(
          SgDeclarationModifier::e_hidden_visibility);
    declaration->set_isModified(true);
  }

  // Other source files can have objects of the same name.  In C++, the names of
  // lambdas and of instances of templates contain the name of an object, too:
  //   next<&counter>()
  void addTag(SgNode *declared) const {
    addGnuAttribute(declared, "abi_tag",
                    {SageBuilder::buildStringVal(
                        uniqueSymbol(source, SgName(), SgName(), "_"))});
  }

  void shareVariable(SgInitializedName *copy) {
    const std::string symbol = uniqueSymbol(source, copy->get_name(), SgName());
    const bool is_inline = isInline(copy);
    for (SgInitializedName *variable :
         {isSgInitializedName(originals.at(copy)), copy}) {
      bool is_first = true;
      SgSourceFile *file = variable == copy ? outlined : source;
      SgScopeStatement *scope = variable->get_scope();
      for (SgNode *node :
           NodeQuery::querySubTree(file, V_SgVariableDeclaration)) {
        auto *declaration = isSgVariableDeclaration(node);
        for (SgInitializedName *other : declaration->get_variables()) {
          if (other->get_name() != copy->get_name() ||
              !isInNamespace(other->get_scope()) ||
              !SgScopeStatement::isEquivalentScope(other->get_scope(), scope))
            continue;
          SgDeclarationGroupStatement *group =
              OmpSupport::getVariableGroup(declaration);
          // extern int counter, other;  in a block can name other variables.
          if (group != nullptr && getLocalExternScope(declaration) != nullptr) {
            OmpSupport::separateDeclarations(group);
            group = nullptr;
          }
          makeExternal(declaration);
          if (group != nullptr)
            makeExternal(group);
          if (!is_Cxx_language())
            other->set_register_name_string(symbol);
          else if (is_first)
            addTag(other);
          // The file doesn't write functions of these lists either.
          if (getEnclosingNode<SgAuxiliaryDeclarationList>(declaration) ==
              nullptr)
            is_first = false;
          if (is_inline) {
            if (group != nullptr)
              OmpSupport::separateDeclarations(group);
            declaration->set_inline_kind(
                SgVariableDeclaration::inline_kind::written);
          } else if (variable == copy) {
            OmpSupport::declareExternally(declaration);
          } else if (is_Cxx_language() && OmpSupport::isConstant(other)) {
            // const std::string name = "x";
            declaration->get_declarationModifier()
                .get_storageModifier()
                .setExtern();
            // Without an initializer, extern const std::string name; defines
            // nothing.
            if (auto *value =
                    isSgConstructorInitializer(other->get_initializer()))
              if (value->get_args()->get_expressions().empty())
                value->set_is_braced_initialized(true);
          }
        }
      }
    }
  }

  // static int f(void), g(void);
  static void separateFunction(SgFunctionDeclaration *function) {
    for (SgFunctionDeclaration *declaration : getDeclarations(function))
      if (auto *group =
              isSgDeclarationGroupStatement(declaration->get_parent()))
        OmpSupport::separateDeclarations(group);
  }

  // The declarations of a function in its namespace, in their order
  static std::vector<SgFunctionDeclaration *>
  getDeclarations(SgFunctionDeclaration *function) {
    std::vector<SgFunctionDeclaration *> declarations;
    for (SgNode *node : NodeQuery::querySubTree(
             getEnclosingSourceFile(function), V_SgFunctionDeclaration)) {
      auto *declaration = isSgFunctionDeclaration(node);
      SgNode *owner = declaration->get_parent();
      if (isSgDeclarationGroupStatement(owner) != nullptr)
        owner = owner->get_parent();
      if (declaration->get_firstNondefiningDeclaration() ==
              function->get_firstNondefiningDeclaration() &&
          isInNamespace(owner))
        declarations.push_back(declaration);
    }
    return declarations;
  }

  void shareFunction(SgFunctionDeclaration *copy) {
    const std::string symbol = uniqueSymbol(source, copy->get_name(), SgName());
    auto *original = isSgFunctionDeclaration(originals.at(copy));
    // Only the definition tells what such a function returns.
    const bool is_deduced = Outliner::hasDeducedReturnType(copy);
    for (SgFunctionDeclaration *function : {original, copy}) {
      separateFunction(function);
      SgFunctionDeclaration *first =
          isSgFunctionDeclaration(function->get_firstNondefiningDeclaration());
      // The linker keeps one definition of an inline function, and constexpr
      // implies inline.
      if (function == copy && !copy->get_is_constexpr() && !is_deduced) {
        Outliner::forgetCaptures(function);
        replaceFunctionDefinitionWithDeclaration(function);
      } else if (!is_Cxx_language() &&
                 getDeclarations(function).front() == function) {
        // The first declaration has the symbol.  A definition cannot have one.
        insertStatementBefore(function, buildFunctionPrototype(function));
      }
      bool is_first = true;
      for (SgFunctionDeclaration *declaration : getDeclarations(first)) {
        makeExternal(declaration);
        // Without static, inline does not define a function in C.
        if (is_deduced)
          declaration->get_functionModifier().setInline();
        else
          declaration->get_functionModifier().unsetInline();
        if (is_first && is_Cxx_language())
          addTag(declaration);
        else if (is_first)
          declaration->set_asm_name(symbol);
        is_first = false;
      }
    }
  }

  // The source file names an object outside of the classes around it.
  void requireAccess(SgDeclarationStatement *declaration,
                     const SgName &name) const {
    while (auto *definition = isSgClassDefinition(declaration->get_scope())) {
      for (SgNode *node :
           NodeQuery::querySubTree(definition, V_SgDeclarationStatement)) {
        auto *member = isSgDeclarationStatement(node);
        if (member->get_scope() == definition &&
            (member == declaration ||
             (member->get_firstNondefiningDeclaration() != nullptr &&
              member->get_firstNondefiningDeclaration() ==
                  declaration->get_firstNondefiningDeclaration())) &&
            !member->get_declarationModifier().get_accessModifier().isPublic())
          failUnsharedStatic(member, name);
      }
      declaration = definition->get_declaration();
    }
  }

  void passAddress(SgNode *copy, const std::set<SgExpression *> &uses) {
    auto *variable = isSgInitializedName(copy);
    auto *function = isSgFunctionDeclaration(copy);
    const auto typeOf = [](SgNode *object, SgExpression *use) -> SgType * {
      if (auto *variable = isSgInitializedName(object))
        return Rose::AST::referencedType(variable->get_type());
      // The type of an instance has the names of the template: int(T)
      auto *function = isSgFunctionDeclaration(object);
      SgType *type =
          isInstance(function) ? use->get_type() : function->get_type();
      // Static member functions, too
      return SageBuilder::buildFunctionType(isSgFunctionType(type));
    };
    const std::string name =
        variable != nullptr ? uniqueSymbol(source, variable->get_name(),
                                           variable->get_qualified_name(), "_")
                            : uniqueSymbol(source, function->get_name(),
                                           function->get_mangled_name(), "_");
    SgType *type = SageBuilder::buildConstType(
        SageBuilder::buildPointerType(SageBuilder::buildVoidType()));
    const auto declare = [&](SgSourceFile *file, SgInitializer *address) {
      SgVariableDeclaration *declaration =
          SageBuilder::buildVariableDeclaration(name, type, address,
                                                file->get_globalScope());
      if (address == nullptr || is_Cxx_language())
        setExtern(declaration);
      if (is_hidden)
        declaration->get_declarationModifier().set_gnu_attribute_visibility(
            SgDeclarationModifier::e_hidden_visibility);
      return declaration;
    };

    // Another file with outlined functions uses it, too.
    if (source->get_globalScope()->lookup_variable_symbol(name) == nullptr) {
      SgNode *original = originals.at(copy);
      SgExpression *object = nullptr;
      if (auto *shared = isSgInitializedName(original)) {
        requireAccess(getVariableDeclaration(shared), shared->get_name());
        object = SageBuilder::buildVarRefExp(shared, source->get_globalScope());
      } else {
        auto *shared_function = isSgFunctionDeclaration(original);
        requireAccess(shared_function, shared_function->get_name());
        // next<int>
        SgExpression *use = *uses.begin();
        object = isSgFunctionRefExp(use) != nullptr
                     ? SageBuilder::buildFunctionRefExp(shared_function)
                     : copyExpression(isSgExpression(originals.at(use)));
      }
      SgType *pointer = SageBuilder::buildPointerType(typeOf(original, object));
      SgExpression *address = SageBuilder::buildAddressOfOp(
          object, pointer, SgAddressOfOp::e_address_operand_object);
      // The type tells which one of several functions it is.
      if (function != nullptr && is_Cxx_language())
        address = SageBuilder::buildCastExp(address, pointer,
                                            SgCastExp::e_C_style_cast);
      address = SageBuilder::buildCastExp(
          address, SageBuilder::buildPointerType(SageBuilder::buildVoidType()),
          SgCastExp::e_C_style_cast);
      appendStatement(
          declare(source, SageBuilder::buildAssignInitializer(address, type)),
          source->get_globalScope());
    }

    const SgDeclarationStatementPtrList &statements =
        outlined->get_globalScope()->get_declarations();
    const auto first = std::find_if(
        statements.begin(), statements.end(), [&uses](SgStatement *statement) {
          return std::any_of(uses.begin(), uses.end(),
                             [statement](SgExpression *use) {
                               return isAncestor(statement, use);
                             });
        });
    ROSE_ASSERT(first != statements.end());
    SgVariableDeclaration *declaration = declare(outlined, nullptr);
    insertStatementBefore(*first, declaration);
    for (SgExpression *use : uses) {
      SgType *object_type = typeOf(copy, use);
      SgExpression *object = SageBuilder::buildPointerDerefExp(
          SageBuilder::buildCastExp(SageBuilder::buildVarRefExp(declaration),
                                    SageBuilder::buildPointerType(object_type),
                                    SgCastExp::e_C_style_cast),
          object_type);
      object->set_need_paren(true);
      publishGeneratedSubtreeOutputOwner(object, getEnclosingStatement(use));
      replaceExpression(use, object);
    }
  }

  SgSourceFile *source;
  SgSourceFile *outlined;
  const std::map<SgNode *, SgNode *> &originals;
  const bool is_hidden;
  std::set<SgFunctionDeclaration *> regions;
  std::set<SgInitializedName *> variables;
  std::set<SgFunctionDeclaration *> functions;
  // What of the headers has two addresses
  std::set<SgLocatedNode *> reported;
  // The variables and functions whose addresses the source file passes
  std::map<SgNode *, std::set<SgExpression *>> addresses;
  // The variables that only the source file defines, although other files can't
  // name them
  std::set<SgInitializedName *> declared;
  // The constants that have another value in the copy, so that it can't define
  // them
  std::vector<SgVariableDeclaration *> different;
  std::set<SgNode *> visited;
  std::map<SgFunctionDeclaration *, State> states;
  std::map<SgInitializedName *, bool> other_values;
};

} // namespace

// The standard defines unnamed namespaces as ones with a unique name:
//   namespace unnamed_rex_1f { ... }  using namespace unnamed_rex_1f;
void OmpSupport::nameUnnamedNamespaces(SgSourceFile *file) {
  if (!is_Cxx_language())
    return;
  // The parts of each namespace, in their order
  std::vector<std::vector<SgNamespaceDeclarationStatement *>> spaces;
  std::map<SgNamespaceDefinitionStatement *, std::size_t> indexes;
  for (SgNode *node :
       NodeQuery::querySubTree(file, V_SgNamespaceDeclarationStatement)) {
    auto *part = isSgNamespaceDeclarationStatement(node);
    if (!part->get_isUnnamedNamespace())
      continue;
    const auto known = indexes.emplace(
        part->get_definition()->get_global_definition(), spaces.size());
    if (known.second)
      spaces.emplace_back();
    spaces[known.first->second].push_back(part);
  }
  for (auto space = spaces.begin(); space != spaces.end();)
    if (std::all_of(space->begin(), space->end(),
                    [file](SgNamespaceDeclarationStatement *part) {
                      return canHaveName(part, file);
                    }))
      ++space;
    else
      space = spaces.erase(space);
  if (spaces.empty())
    return;

  // Both files can still define and inline the functions.
  for (SgFunctionDeclaration *function : generateFunctionDefinitionsList(file))
    if (isInUnnamedNamespace(function->get_scope()) &&
        !(isInNamespace(function->get_scope()) && isStatic(function)) &&
        isSgClassDefinition(function->get_parent()) == nullptr &&
        isSgTemplateFunctionDeclaration(function) == nullptr &&
        isSgTemplateMemberFunctionDeclaration(function) == nullptr &&
        !isInstance(function) && !function->get_is_constexpr()) {
      function->get_functionModifier().setInline();
      function->set_isModified(true);
    }

  for (const std::vector<SgNamespaceDeclarationStatement *> &parts : spaces) {
    SgNamespaceDeclarationStatement *first = parts.front();
    SgScopeStatement *scope = first->get_scope();
    SgNamespaceSymbol *symbol =
        scope->get_symbol_table()->find_namespace(first->get_name());
    ROSE_ASSERT(symbol != nullptr);
    const SgName name =
        uniqueSymbol(file, "unnamed", scope->get_qualified_name(), "_");
    scope->remove_symbol(symbol);
    for (SgNamespaceDeclarationStatement *part : parts) {
      part->set_name(name);
      part->set_isUnnamedNamespace(false);
      part->set_isModified(true);
    }
    scope->insert_symbol(name, symbol);
    if (!first->get_isInlinedNamespace())
      insertStatementAfter(first,
                           SageBuilder::buildUsingDirectiveStatement(first));
  }
  SgNode::clearGlobalMangledNameMap();
}

void OmpSupport::shareStatics(
    SgSourceFile *source, SgSourceFile *outlined,
    const std::vector<SgFunctionDeclaration *> &functions,
    const std::map<SgNode *, SgNode *> &originals, bool is_hidden) {
  SharedStatics statics(source, outlined, originals, is_hidden);
  statics.find(functions);
  statics.share();
}
