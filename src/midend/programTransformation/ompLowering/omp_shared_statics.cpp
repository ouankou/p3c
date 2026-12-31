// Outlined functions can have a file of their own on the host, which starts as
// a copy of the source file.
//
// Variables and functions with internal linkage then exist twice.  That is
// right for the values of constants, and for functions without storage of
// their own, which compilers can inline.  Everything else has to stay one
// object: the source file keeps the definition, and gives it external linkage
// under a symbol of its own.

#include "omp_lowering.h"

#include "sage3basic.h"

#include "Outliner.hh"
#include "sageBuilder.h"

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

// Whether a constant can point to an object that has no name
bool hasUnnamedObjects(SgInitializedName *constant) {
  SgInitializer *value = constant->get_initializer();
  return value != nullptr &&
         (!NodeQuery::querySubTree(value, V_SgStringVal).empty() ||
          !NodeQuery::querySubTree(value, V_SgCompoundLiteralExp).empty());
}

// Whether the use of a variable can tell its object from a copy
bool needsObject(SgVarRefExp *reference) {
  SgInitializedName *variable = reference->get_symbol()->get_declaration();
  return !OmpSupport::isConstant(variable) || usesAddress(reference) ||
         hasUnnamedObjects(variable) ||
         (is_Cxx_language() && variable->get_needs_code_at_run_time());
}

// Something of the source file that another file can't use
[[noreturn]] void failUnsharedStatic(SgDeclarationStatement *declaration,
                                     const SgName &name) {
  const Sg_File_Info *position = declaration->get_file_info();
  std::cerr << "REX_OUTLINER_UNSUPPORTED[static-object]: "
            << position->get_physical_filename() << ":"
            << position->get_physical_line() << ": '" << name.getString()
            << "' belongs to one file only, so a function in a separate file "
               "can't use it"
            << std::endl;
  ROSE_ABORT();
}

SgVariableDeclaration *getVariableDeclaration(SgInitializedName *variable) {
  return isSgVariableDeclaration(variable->get_declaration());
}

bool isInNamespace(SgNode *node) {
  return isSgGlobal(node) != nullptr ||
         isSgNamespaceDefinitionStatement(node) != nullptr;
}

// The function that an expression names
SgFunctionDeclaration *namedFunction(SgNode *expression) {
  if (auto *reference = isSgFunctionRefExp(expression))
    return reference->get_symbol()->get_declaration();
  if (auto *reference = isSgTemplateFunctionRefExp(expression))
    return reference->get_symbol()->get_declaration();
  if (auto *reference = isSgNonrealRefExp(expression))
    return reference->get_resolved_function_declaration();
  return nullptr;
}

SgFunctionDeclaration *definition(SgFunctionDeclaration *function) {
  auto *result = isSgFunctionDeclaration(function->get_definingDeclaration());
  return result != nullptr && result->get_definition() != nullptr ? result
                                                                  : nullptr;
}

// The symbol of a static in this source file, which no other file can have
std::string uniqueSymbol(const SgSourceFile *source, const SgName &name,
                         const SgName &full_name) {
  std::uint64_t hash = 0xcbf29ce484222325u;
  for (unsigned char c :
       source->get_file_info()->get_filenameString() + full_name.getString())
    hash = (hash ^ c) * 0x100000001b3u;
  std::ostringstream symbol;
  symbol << name.getString() << ".rex." << std::hex << hash;
  return symbol.str();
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
    // Both files define the inline functions and the templates of C++, and
    // programs can use either one.
    if (!is_Cxx_language())
      return;
    for (SgNode *node :
         NodeQuery::querySubTree(outlined, V_SgFunctionDeclaration)) {
      auto *function = isSgFunctionDeclaration(node);
      if (function->get_definition() != nullptr &&
          isInFile(function, outlined) &&
          !OmpSupport::hasInternalLinkage(function))
        visit(function);
    }
  }

  void share() {
    for (SgInitializedName *variable : variables)
      shareVariable(variable);
    for (SgFunctionDeclaration *function : functions)
      shareFunction(function);
  }

private:
  static bool isInFile(const SgLocatedNode *node, const SgSourceFile *file) {
    return node->get_file_info()->get_physical_file_id() ==
           file->get_file_info()->get_physical_file_id();
  }

  bool canShare(SgDeclarationStatement *declaration, SgNode *identity) const {
    // Other files include the headers of the source file, too.
    return isInFile(declaration, outlined) &&
           isInFile(isSgLocatedNode(originals.at(identity)), source) &&
           !OmpSupport::isInUnnamedNamespace(declaration) &&
           isSgTemplateVariableDeclaration(declaration) == nullptr &&
           isSgTemplateFunctionDeclaration(declaration) == nullptr &&
           isSgTemplateInstantiationFunctionDecl(declaration) == nullptr;
  }

  // Follow everything that the outlined functions use.
  void visit(SgFunctionDeclaration *function) {
    if (visited.insert(function).second)
      visitUses(function->get_definition());
  }

  void visitUses(SgNode *tree) {
    for (SgNode *node : NodeQuery::querySubTree(tree, V_SgVarRefExp)) {
      auto *reference = isSgVarRefExp(node);
      SgInitializedName *variable = reference->get_symbol()->get_declaration();
      SgVariableDeclaration *declaration = getVariableDeclaration(variable);
      if (declaration == nullptr ||
          !OmpSupport::hasInternalLinkage(declaration))
        continue;
      if (needsObject(reference) && canShare(declaration, variable))
        addVariable(variable);
      else if (!OmpSupport::isConstant(variable))
        failUnsharedStatic(declaration, variable->get_name());
      else if (visited.insert(variable).second && variable->get_initializer())
        visitUses(variable->get_initializer());
    }
    for (SgNode *node : NodeQuery::querySubTree(tree, V_SgExpression)) {
      SgFunctionDeclaration *function = namedFunction(node);
      if (function == nullptr || (function = definition(function)) == nullptr)
        continue;
      if (OmpSupport::hasInternalLinkage(function) &&
          regions.count(function) == 0) {
        auto *call = getEnclosingNode<SgFunctionCallExp>(node);
        const bool is_called =
            call != nullptr &&
            OmpSupport::withoutConversions(call->get_function()) == node;
        const bool has_storage = hasStorage(function);
        if ((!is_called || has_storage) && canShare(function, function)) {
          functions.insert(function);
          continue;
        }
        if (has_storage)
          failUnsharedStatic(function, function->get_name());
      }
      visit(function);
    }
  }

  // Does a function have a static variable that has to be one object?  Regions
  // of the function are functions by now.
  bool hasStorage(SgFunctionDeclaration *function) {
    const auto known = storage.emplace(function, false);
    if (!known.second)
      return known.first->second;
    bool result = false;
    for (SgNode *node : NodeQuery::querySubTree(function->get_definition(),
                                                V_SgVariableDeclaration))
      if (auto *declaration = isSgVariableDeclaration(node);
          isStatic(declaration))
        for (SgInitializedName *variable : declaration->get_variables())
          result = result || !OmpSupport::isConstant(variable);
    for (SgNode *node :
         NodeQuery::querySubTree(function->get_definition(), V_SgVarRefExp)) {
      auto *reference = isSgVarRefExp(node);
      SgInitializedName *variable = reference->get_symbol()->get_declaration();
      SgVariableDeclaration *declaration = getVariableDeclaration(variable);
      result =
          result || (declaration != nullptr && isStatic(declaration) &&
                     getEnclosingFunctionDefinition(declaration) != nullptr &&
                     needsObject(reference));
    }
    for (SgNode *node :
         NodeQuery::querySubTree(function->get_definition(), V_SgExpression)) {
      SgFunctionDeclaration *region = namedFunction(node);
      if (!result && region != nullptr &&
          (region = definition(region)) != nullptr &&
          regions.count(region) != 0)
        result = hasStorage(region);
    }
    storage[function] = result;
    return result;
  }

  // The variables of one declaration share its storage class.
  void addVariable(SgInitializedName *variable) {
    if (!variables.insert(variable).second)
      return;
    if (SgDeclarationGroupStatement *group =
            OmpSupport::getVariableGroup(getVariableDeclaration(variable)))
      for (SgDeclarationStatement *member : group->get_declarations())
        for (SgInitializedName *other :
             isSgVariableDeclaration(member)->get_variables())
          addVariable(other);
  }

  void makeExternal(SgDeclarationStatement *declaration) const {
    SgDeclarationModifier &modifier = declaration->get_declarationModifier();
    modifier.get_storageModifier().setDefault();
    if (is_hidden)
      modifier.set_gnu_attribute_visibility(
          SgDeclarationModifier::e_hidden_visibility);
    declaration->set_isModified(true);
  }

  void shareVariable(SgInitializedName *copy) {
    const std::string symbol =
        uniqueSymbol(source, copy->get_name(),
                     is_Cxx_language() ? copy->get_qualified_name() : SgName());
    // Constant expressions can use the value.
    const bool is_inline = is_Cxx_language() && OmpSupport::isConstant(copy) &&
                           !copy->get_needs_code_at_run_time();
    for (SgInitializedName *variable :
         {isSgInitializedName(originals.at(copy)), copy}) {
      // Another file with outlined functions uses it, too.
      if (variable != copy && variable->get_register_name_string() == symbol)
        continue;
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
          makeExternal(declaration);
          SgDeclarationGroupStatement *group =
              OmpSupport::getVariableGroup(declaration);
          if (group != nullptr)
            makeExternal(group);
          other->set_register_name_string(symbol);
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

  // Declare a function in front of its definition.  Only the declaration has
  // its default arguments then.
  static void declareInFront(SgFunctionDeclaration *function) {
    insertStatementBefore(function, buildFunctionPrototype(function));
    for (SgFunctionParameterList *list :
         {function->get_parameterList(), function->get_parameterList_syntax()})
      if (list != nullptr)
        for (SgInitializedName *parameter : list->get_args())
          if (SgInitializer *value = parameter->get_initializer()) {
            parameter->set_initializer(nullptr);
            value->set_parent(nullptr);
            discardAST(value);
          }
  }

  void shareFunction(SgFunctionDeclaration *copy) {
    const std::string symbol =
        uniqueSymbol(source, copy->get_name(),
                     is_Cxx_language() ? copy->get_mangled_name() : SgName());
    auto *original = isSgFunctionDeclaration(originals.at(copy));
    for (SgFunctionDeclaration *function : {original, copy}) {
      // Another file with outlined functions uses it, too.
      if (function == original &&
          getDeclarations(function).front()->get_asm_name() == symbol)
        continue;
      separateFunction(function);
      SgFunctionDeclaration *first =
          isSgFunctionDeclaration(function->get_firstNondefiningDeclaration());
      if (function == copy) {
        Outliner::forgetCaptures(function);
        replaceFunctionDefinitionWithDeclaration(function);
      } else if (getDeclarations(function).front() == function) {
        // The first declaration has the symbol.  A definition cannot have one.
        declareInFront(function);
      }
      bool is_first = true;
      for (SgFunctionDeclaration *declaration : getDeclarations(first)) {
        makeExternal(declaration);
        // Without static, inline does not define a function in C.
        declaration->get_functionModifier().unsetInline();
        if (is_first)
          declaration->set_asm_name(symbol);
        is_first = false;
      }
    }
  }

  SgSourceFile *source;
  SgSourceFile *outlined;
  const std::map<SgNode *, SgNode *> &originals;
  const bool is_hidden;
  std::set<SgFunctionDeclaration *> regions;
  std::set<SgInitializedName *> variables;
  std::set<SgFunctionDeclaration *> functions;
  std::set<SgNode *> visited;
  std::map<SgFunctionDeclaration *, bool> storage;
};

} // namespace

void OmpSupport::shareStatics(
    SgSourceFile *source, SgSourceFile *outlined,
    const std::vector<SgFunctionDeclaration *> &functions,
    const std::map<SgNode *, SgNode *> &originals, bool is_hidden) {
  SharedStatics statics(source, outlined, originals, is_hidden);
  statics.find(functions);
  statics.share();
}
