// The outlined functions of a C program have a file of their own on the host,
// which starts as a copy of the source file.  Those of a C++ program stay in
// the source file, so this code never sees C++.
//
// Variables and functions with internal linkage then exist twice.  That is
// right for the values of constants, and for functions without storage of
// their own, which compilers can inline.  Everything else has to stay one
// object: the source file keeps the definition, and gives it external linkage
// under a symbol of its own.

#include "omp_lowering.h"

#include "sage3basic.h"

#include "sageBuilder.h"

#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace SageInterface;

namespace {

bool isConstant(SgInitializedName *variable) {
  SgType *type = variable->get_type();
  while (SgArrayType *array =
             isSgArrayType(type->stripType(SgType::STRIP_TYPEDEF_TYPE)))
    type = array->get_base_type();
  return isConstType(type) && !isVolatileType(type);
}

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
  return !isConstant(variable) || usesAddress(reference) ||
         hasUnnamedObjects(variable);
}

SgVariableDeclaration *getVariableDeclaration(SgInitializedName *variable) {
  return isSgVariableDeclaration(variable->get_declaration());
}

// The symbol of a static in this source file, which no other file can have
std::string uniqueSymbol(const SgSourceFile *source, const SgName &name) {
  std::uint64_t hash = 0xcbf29ce484222325u;
  for (unsigned char c : source->get_file_info()->get_filenameString())
    hash = (hash ^ c) * 0x100000001b3u;
  std::ostringstream symbol;
  symbol << name.getString() << ".rex." << std::hex << hash;
  return symbol.str();
}

class SharedStatics {
public:
  SharedStatics(SgSourceFile *source, SgSourceFile *outlined)
      : source(source), outlined(outlined),
        source_scope(source->get_globalScope()),
        outlined_scope(outlined->get_globalScope()) {}

  void find() {
    for (SgNode *node : NodeQuery::querySubTree(source, V_SgFunctionRefExp)) {
      const SgName name = calledName(isSgFunctionRefExp(node));
      if (definition(source_scope, name) == nullptr)
        if (SgFunctionDeclaration *function = definition(outlined_scope, name))
          visit(function);
    }
  }

  void share() {
    for (const SgName &name : variables)
      shareVariable(name);
    for (const SgName &name : functions)
      shareFunction(name);
  }

private:
  static SgName calledName(SgFunctionRefExp *reference) {
    return reference->get_symbol()->get_name();
  }

  static SgFunctionDeclaration *definition(SgGlobal *scope,
                                           const SgName &name) {
    SgFunctionSymbol *symbol = scope->get_symbol_table()->find_function(name);
    if (symbol == nullptr)
      return nullptr;
    auto *function = isSgFunctionDeclaration(
        symbol->get_declaration()->get_definingDeclaration());
    return function != nullptr && function->get_definition() != nullptr
               ? function
               : nullptr;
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
      if (declaration == nullptr || variable->get_scope() != outlined_scope ||
          !isStatic(declaration))
        continue;
      if (needsObject(reference))
        addVariable(variable);
      else if (visited.insert(variable).second && variable->get_initializer())
        visitUses(variable->get_initializer());
    }
    for (SgNode *node : NodeQuery::querySubTree(tree, V_SgFunctionRefExp)) {
      auto *reference = isSgFunctionRefExp(node);
      const SgName name = calledName(reference);
      SgFunctionDeclaration *function = definition(outlined_scope, name);
      if (function == nullptr)
        continue;
      auto *call = getEnclosingNode<SgFunctionCallExp>(reference);
      const bool is_called =
          call != nullptr &&
          OmpSupport::withoutConversions(call->get_function()) == reference;
      if (isStatic(function) && definition(source_scope, name) != nullptr &&
          (!is_called || hasStorage(function)))
        functions.insert(name);
      else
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
          result = result || !isConstant(variable);
    for (SgNode *node :
         NodeQuery::querySubTree(function->get_definition(), V_SgVarRefExp)) {
      auto *reference = isSgVarRefExp(node);
      SgInitializedName *variable = reference->get_symbol()->get_declaration();
      SgVariableDeclaration *declaration = getVariableDeclaration(variable);
      result = result || (declaration != nullptr && isStatic(declaration) &&
                          variable->get_scope() != outlined_scope &&
                          needsObject(reference));
    }
    for (SgNode *node : NodeQuery::querySubTree(function->get_definition(),
                                                V_SgFunctionRefExp)) {
      const SgName name = calledName(isSgFunctionRefExp(node));
      SgFunctionDeclaration *region = definition(outlined_scope, name);
      if (!result && region != nullptr &&
          definition(source_scope, name) == nullptr)
        result = hasStorage(region);
    }
    storage[function] = result;
    return result;
  }

  // The variables of one declaration share its storage class.
  void addVariable(SgInitializedName *variable) {
    if (!variables.insert(variable->get_name()).second)
      return;
    if (SgDeclarationGroupStatement *group =
            OmpSupport::getVariableGroup(getVariableDeclaration(variable)))
      for (SgDeclarationStatement *member : group->get_declarations())
        for (SgInitializedName *other :
             isSgVariableDeclaration(member)->get_variables())
          addVariable(other);
  }

  static void makeExternal(SgDeclarationStatement *declaration) {
    SgDeclarationModifier &modifier = declaration->get_declarationModifier();
    modifier.get_storageModifier().setDefault();
    modifier.set_gnu_attribute_visibility(
        SgDeclarationModifier::e_hidden_visibility);
    declaration->set_isModified(true);
  }

  void shareVariable(const SgName &name) {
    const std::string symbol = uniqueSymbol(source, name);
    for (SgGlobal *scope : {source_scope, outlined_scope})
      for (SgNode *node :
           NodeQuery::querySubTree(scope, V_SgVariableDeclaration)) {
        auto *declaration = isSgVariableDeclaration(node);
        for (SgInitializedName *variable : declaration->get_variables()) {
          if (variable->get_name() != name || variable->get_scope() != scope)
            continue;
          makeExternal(declaration);
          if (SgDeclarationGroupStatement *group =
                  OmpSupport::getVariableGroup(declaration))
            makeExternal(group);
          variable->set_register_name_string(symbol);
          if (scope == outlined_scope)
            OmpSupport::declareExternally(declaration);
        }
      }
  }

  // static int f(void), g(void);
  static void separateFunction(SgGlobal *scope, const SgName &name) {
    const SgDeclarationStatementPtrList declarations =
        scope->get_declarations();
    for (SgDeclarationStatement *statement : declarations) {
      auto *group = isSgDeclarationGroupStatement(statement);
      if (group == nullptr)
        continue;
      const auto &members = group->get_declarations();
      if (std::any_of(members.begin(), members.end(),
                      [&](SgDeclarationStatement *member) {
                        auto *function = isSgFunctionDeclaration(member);
                        return function != nullptr &&
                               function->get_name() == name;
                      }))
        OmpSupport::separateDeclarations(group);
    }
  }

  void shareFunction(const SgName &name) {
    const std::string symbol = uniqueSymbol(source, name);
    for (SgGlobal *scope : {source_scope, outlined_scope})
      separateFunction(scope, name);
    replaceFunctionDefinitionWithDeclaration(definition(outlined_scope, name));
    // The first declaration has the symbol.  A definition cannot have one.
    SgFunctionDeclaration *source_definition = definition(source_scope, name);
    insertStatementBefore(source_definition,
                          buildFunctionPrototype(source_definition));
    for (SgGlobal *scope : {source_scope, outlined_scope}) {
      bool is_first = true;
      for (SgDeclarationStatement *statement : scope->get_declarations()) {
        auto *function = isSgFunctionDeclaration(statement);
        if (function == nullptr || function->get_name() != name)
          continue;
        makeExternal(function);
        // Without static, inline does not define a function in C.
        function->get_functionModifier().unsetInline();
        if (is_first)
          function->set_asm_name(symbol);
        is_first = false;
      }
    }
  }

  SgSourceFile *source;
  SgSourceFile *outlined;
  SgGlobal *source_scope;
  SgGlobal *outlined_scope;
  std::set<SgName> variables;
  std::set<SgName> functions;
  std::set<SgNode *> visited;
  std::map<SgFunctionDeclaration *, bool> storage;
};

SgArrayType *arrayWithoutBound(SgInitializedName *variable) {
  auto *array = isSgArrayType(variable->get_type()->stripType(
      SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_MODIFIER_TYPE));
  return array != nullptr && array->get_index() == nullptr ? array : nullptr;
}

template <class Visit> void visitVariables(SgGlobal *scope, Visit visit) {
  for (SgNode *node : NodeQuery::querySubTree(scope, V_SgVariableDeclaration))
    for (SgInitializedName *variable :
         isSgVariableDeclaration(node)->get_variables())
      if (variable->get_scope() == scope)
        visit(variable);
}

// Only the definition of an array has the initializer that can give it its
// number of elements.
void completeArrays(SgGlobal *source, SgGlobal *outlined) {
  std::map<SgName, SgExpression *> bounds;
  visitVariables(source, [&](SgInitializedName *variable) {
    SgExpression *value = variable->get_initializer();
    if (value == nullptr || arrayWithoutBound(variable) == nullptr)
      return;
    if (auto *assignment = isSgAssignInitializer(value))
      value = assignment->get_operand();
    auto *complete = isSgArrayType(value->get_type());
    ROSE_ASSERT(complete != nullptr && complete->get_index() != nullptr);
    bounds[variable->get_name()] = complete->get_index();
  });
  visitVariables(outlined, [&](SgInitializedName *variable) {
    const auto bound = bounds.find(variable->get_name());
    SgArrayType *array = arrayWithoutBound(variable);
    if (bound == bounds.end() || array == nullptr ||
        variable->get_initializer() != nullptr)
      return;
    // The qualifiers of an array are those of its elements.
    SgType *element = array->get_base_type();
    if (isConstType(variable->get_type()) && !isConstType(element))
      element = SageBuilder::buildConstType(element);
    if (isVolatileType(variable->get_type()) && !isVolatileType(element))
      element = SageBuilder::buildVolatileType(element);
    variable->set_type(
        SageBuilder::buildArrayType(element, copyExpression(bound->second)));
  });
}

} // namespace

void OmpSupport::shareStatics(SgSourceFile *source, SgSourceFile *outlined) {
  SharedStatics statics(source, outlined);
  statics.find();
  statics.share();
  completeArrays(source->get_globalScope(), outlined->get_globalScope());
}
