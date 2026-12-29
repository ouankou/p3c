// The bounds of a variable-length array are evaluated where the array is
// declared.  An outlined function declares the type of the array again, when
// the variables in the bounds can have other values.  So before anything is
// outlined, each bound gets a constant variable that a region can capture:
//   int a[n][f()];
// becomes
//   long a__bound1 = n;
//   long a__bound2 = f();
//   int a[a__bound1][a__bound2];
// The bounds of a parameter are evaluated ahead of the function's body, which
// can only get them from the type.  The body uses a pointer that has these
// variables in its type:
//   void g(int n, int a[][n]) {
//     long a__bound1 = sizeof(*a) / sizeof(**a);
//     int (*a__array)[a__bound1] = a;
// A type that is a part of an expression has its bounds evaluated there:
//   p = (int (*)[n])q;
// becomes
//   long __array__bound1;
//   p = (__array__bound1 = n, (int (*)[__array__bound1])q);
#include "sage3basic.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "Outliner.hh"
#include "RoseAst.h"
#include "fixupCopy.h"
#include "omp_lowering.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace SageBuilder;

namespace {

SgType *innerType(SgType *type) {
  if (auto *array = isSgArrayType(type))
    return array->get_base_type();
  if (auto *pointer = isSgPointerType(type))
    return pointer->get_base_type();
  if (auto *modifier = isSgModifierType(type))
    return modifier->get_base_type();
  if (auto *reference = isSgReferenceType(type))
    return reference->get_base_type();
  if (auto *reference = isSgRvalueReferenceType(type))
    return reference->get_base_type();
  return nullptr;
}

bool hasBound(SgType *type) {
  auto *array = isSgArrayType(type);
  return array != nullptr && array->get_is_variable_length_array() &&
         array->get_index() != nullptr;
}

// Whether the type has a variable bound, maybe through the name of a type
bool isVariablyModified(SgType *type) {
  while (type != nullptr && !hasBound(type)) {
    auto *alias = isSgTypedefType(type);
    type = alias != nullptr ? alias->get_base_type() : innerType(type);
  }
  return type != nullptr;
}

// Whether a typeof or decltype gives the type a variable bound.  C evaluates
// the operand of such a typeof where it is written:
//   __typeof__(*p++) a;
bool deducesBound(SgType *type) {
  while (type != nullptr) {
    // SgTypedefType::get_base_type() looks through a typeof.
    if (auto *alias = isSgTypedefType(type)) {
      type = isSgTypedefDeclaration(alias->get_declaration())->get_base_type();
      continue;
    }
    SgType *spelled = Rose::AST::spelledType(type);
    if (isVariablyModified(spelled))
      return true;
    type = spelled != nullptr ? spelled : innerType(type);
  }
  return false;
}

// The source of a bound.  Two types with the same bound at the same place have
// the same value for it.
using WrittenBound = std::vector<std::string>;

WrittenBound writtenBound(SgArrayType *array, bool with_places) {
  WrittenBound result;
  for (SgNode *node :
       NodeQuery::querySubTree(array->get_index(), V_SgExpression)) {
    if (isSgCastExp(node) && isSgCastExp(node)->isCompilerGenerated())
      continue;
    result.push_back(node->class_name());
    if (auto *use = isSgVarRefExp(node))
      result.push_back(use->get_symbol()->get_name().getString());
    else if (auto *value = isSgValueExp(node))
      result.push_back(value->get_constant_folded_value_as_string());
    const Sg_File_Info *place = isSgExpression(node)->get_startOfConstruct();
    if (with_places)
      for (int part :
           {place->get_physical_file_id(), place->get_line(), place->get_col()})
        result.push_back(std::to_string(part));
  }
  return result;
}

// The array types that an expression has without being written have no places.
bool hasPlace(SgArrayType *array) {
  const Rose_STL_Container<SgNode *> nodes =
      NodeQuery::querySubTree(array->get_index(), V_SgExpression);
  return std::any_of(nodes.begin(), nodes.end(), [](SgNode *node) {
    return isSgExpression(node)->get_startOfConstruct()->get_line() != 0;
  });
}

// Whether the array is written in the expression and evaluated there:
//   (int (*)[n])p, sizeof(int[n])
bool isWrittenIn(SgLocatedNode *node, SgArrayType *array) {
  auto *cast = isSgCastExp(node);
  return hasPlace(array) && (isSgSizeOfOp(node) != nullptr ||
                             (cast != nullptr && !cast->isCompilerGenerated()));
}

// The expression that the type of another one comes from: a in a[i] and *a
SgExpression *typeOrigin(SgExpression *expression) {
  if (auto *element = isSgPntrArrRefExp(expression))
    return element->get_lhs_operand();
  if (auto *unary = isSgUnaryOp(expression))
    return unary->get_operand();
  auto first = [](SgExpression *left, SgExpression *right) {
    return isVariablyModified(left->get_type()) ? left : right;
  };
  if (auto *choice = isSgConditionalExp(expression))
    return first(choice->get_true_exp(), choice->get_false_exp());
  if (auto *comma = isSgCommaOpExp(expression))
    return comma->get_rhs_operand();
  if (isSgAddOp(expression) || isSgSubtractOp(expression) ||
      isSgAssignOp(expression) || isSgCompoundAssignOp(expression)) {
    auto *binary = isSgBinaryOp(expression);
    return first(binary->get_lhs_operand(), binary->get_rhs_operand());
  }
  return nullptr;
}

class ArrayBounds {
public:
  explicit ArrayBounds(SgFunctionDefinition *definition)
      : definition(definition), body(definition->get_body()) {}

  void run() {
    std::vector<SgDeclarationStatement *> declarations;
    for (SgNode *node : RoseAst(definition)) {
      if (auto *scope = isSgScopeStatement(node))
        for (SgNode *symbol : scope->get_symbol_table()->get_symbols())
          names.insert(isSgSymbol(symbol)->get_name().getString());
      SgType *type = nullptr;
      if (auto *variable = isSgVariableDeclaration(node))
        type = SageInterface::getFirstInitializedName(variable)->get_type();
      else if (auto *alias = isSgTypedefDeclaration(node))
        type = alias->get_base_type();
      if (isVariablyModified(type) &&
          SageInterface::getEnclosingFunctionDefinition(node) == definition)
        declarations.push_back(isSgDeclarationStatement(node));
    }
    const SgInitializedNamePtrList &parameters =
        definition->get_declaration()->get_parameterList()->get_args();
    if (std::any_of(parameters.begin(), parameters.end(),
                    [](SgInitializedName *parameter) {
                      return isVariablyModified(parameter->get_type());
                    })) {
      findReferences(parameters);
      for (SgInitializedName *parameter : parameters)
        if (isVariablyModified(parameter->get_type()))
          nameBoundsOfParameter(parameter);
    }
    for (SgDeclarationStatement *declaration : declarations) {
      separateFromOthers(declaration);
      nameBounds(declaration);
    }
    nameBoundsInExpressions();
    if (named.empty() && pointers.empty())
      return;
    Outliner::projectTypes(body, types);
    for (auto position = pointers.rbegin(); position != pointers.rend();
         ++position)
      SageInterface::prependStatement(*position, body);
  }

private:
  std::string unusedName(const std::string &name) {
    std::string candidate = name;
    for (size_t count = 1; SageInterface::lookupSymbolInParentScopes(
                               candidate, body) != nullptr ||
                           !names.insert(candidate).second;
         ++count)
      candidate = name + "_" + std::to_string(count);
    return candidate;
  }

  SgVariableDeclaration *buildBound(const std::string &name,
                                    SgExpression *value,
                                    SgScopeStatement *scope) {
    SgType *type = buildLongType();
    SgVariableDeclaration *bound = buildVariableDeclaration(
        unusedName(name + "__bound" + std::to_string(++count)), type,
        value != nullptr ? buildAssignInitializer(value, type) : nullptr,
        scope);
    Outliner::addArrayBound(SageInterface::getFirstInitializedName(bound));
    return bound;
  }

  // The statement of a block that another one is in, or a new block around it:
  //   label: if (sizeof(int[n]) > 8)
  static SgStatement *findPosition(SgStatement *statement) {
    while (isSgBasicBlock(statement->get_parent()) == nullptr &&
           isSgLabelStatement(statement->get_parent()) == nullptr &&
           !SageInterface::isBodyStatement(statement))
      statement = isSgStatement(statement->get_parent());
    if (isSgBasicBlock(statement->get_parent()) == nullptr)
      OmpSupport::replaceByBlock(statement);
    return statement;
  }

  // The other declarations can change the bounds of an array:
  //   int a[n], b[a[0]];
  //   for (int i = f(&n), c[n];;)
  static void separateFromOthers(SgDeclarationStatement *declaration) {
    auto *group = isSgDeclarationGroupStatement(declaration->get_parent());
    SgNode *init =
        group != nullptr ? group->get_parent() : declaration->get_parent();
    if (isSgForInitStatement(init) != nullptr) {
      SgBasicBlock *block =
          OmpSupport::replaceByBlock(isSgStatement(init->get_parent()));
      if (group != nullptr)
        SageInterface::moveVariableDeclarationGroup(group, block);
      else
        SageInterface::moveVariableDeclaration(
            isSgVariableDeclaration(declaration), block);
    }
    if (group != nullptr)
      OmpSupport::separateDeclarations(group);
  }

  // The bound stays where it is evaluated.  All uses of the type share it.
  void nameBounds(SgDeclarationStatement *declaration) {
    auto *variable = isSgVariableDeclaration(declaration);
    auto *alias = isSgTypedefDeclaration(declaration);
    SgInitializedName *name =
        variable != nullptr ? SageInterface::getFirstInitializedName(variable)
                            : nullptr;
    // Each check of a condition evaluates the bounds of its declaration again.
    SgNode *parent = declaration->get_parent();
    if (isSgWhileStmt(parent) != nullptr || isSgForStatement(parent) != nullptr)
      failPlace(declaration);
    SgStatement *position = findPosition(declaration);
    count = 0;
    SgType *type = name != nullptr ? name->get_type() : alias->get_base_type();
    for (SgType *part = type; part != nullptr; part = innerType(part)) {
      if (!hasBound(part) || named.count(part) != 0)
        continue;
      auto *array = isSgArrayType(part);
      const WrittenBound written = writtenBound(array, true);
      named.emplace(array, writtenBound(array, false));
      SgExpression *value = array->get_index();
      value->set_parent(nullptr);
      SgVariableDeclaration *bound =
          buildBound(name != nullptr ? name->get_name() : alias->get_name(),
                     value, isSgScopeStatement(position->get_parent()));
      SageInterface::insertStatementBefore(position, bound);
      bounds[written] = variables[array] = bound;
      SgExpression *use = buildVarRefExp(bound);
      array->set_index(use);
      use->set_parent(array);
    }
    // A region can't use the name of such a type.
    if (alias != nullptr)
      types.insertCopiedNodePair(
          alias->get_type(),
          SageInterface::materializeTypeWithCopyMap(type, types));
  }

  // All references in the body, and in the bounds of its types:
  //   int b[a[0][0]];
  // The bounds of parameters are not evaluated in the body, but a bound that is
  // written there can look like one of them.
  void findReferences(const SgInitializedNamePtrList &parameters) {
    std::set<WrittenBound> evaluated;
    for (SgInitializedName *parameter : parameters)
      for (SgType *part = parameter->get_type(); part != nullptr;
           part = innerType(part))
        if (hasBound(part))
          for (bool with_places : {false, true})
            evaluated.insert(writtenBound(isSgArrayType(part), with_places));
    std::set<SgNode *> found = {body};
    std::vector<SgNode *> trees = {body};
    while (!trees.empty()) {
      SgNode *tree = trees.back();
      trees.pop_back();
      for (SgNode *node : RoseAst(tree)) {
        if (auto *use = isSgVarRefExp(node))
          references.push_back(use);
        for (const auto &member : node->returnDataMemberPointers())
          for (SgType *part = isSgType(member.first); part != nullptr;
               part = innerType(part)) {
            if (!hasBound(part))
              continue;
            auto *array = isSgArrayType(part);
            if (evaluated.count(writtenBound(array, hasPlace(array))) == 0 &&
                found.insert(array->get_index()).second)
              trees.push_back(array->get_index());
          }
      }
    }
  }

  void nameBoundsOfParameter(SgInitializedName *parameter) {
    const std::string name = parameter->get_name().getString();
    auto *symbol =
        isSgVariableSymbol(parameter->get_symbol_from_symbol_table());
    std::vector<SgVarRefExp *> uses;
    std::copy_if(references.begin(), references.end(), std::back_inserter(uses),
                 [&](SgVarRefExp *use) { return use->get_symbol() == symbol; });
    if (uses.empty())
      return;
    std::vector<SgVariableDeclaration *> declarations;
    SgExpression *element = buildVarRefExp(symbol);
    count = 0;
    for (SgType *part = parameter->get_type(); part != nullptr;
         part = innerType(part)) {
      if (hasBound(part)) {
        auto *array = isSgArrayType(part);
        SgType *size = SageInterface::requireTargetSizeType(body);
        SgExpression *value = buildDivideOp(
            buildSizeOfOp(SageInterface::copyExpression(element), size),
            buildSizeOfOp(
                buildPointerDerefExp(SageInterface::copyExpression(element),
                                     array->get_base_type()),
                size),
            size);
        declarations.push_back(buildBound(name, value, body));
        variables[array] = declarations.back();
        if (hasPlace(array))
          bounds[writtenBound(array, true)] = declarations.back();
      }
      // Only the type of a pointer in memory matters.  The pointer to it can be
      // null, so don't read it.
      if (isSgPointerType(part) != nullptr &&
          isSgPointerDerefExp(element) != nullptr) {
        element =
            buildConditionalExp(buildIntVal(1), buildIntVal(0), element, part);
        element->set_need_paren(true);
      }
      if (isSgModifierType(part) == nullptr && innerType(part) != nullptr)
        element = buildPointerDerefExp(element, innerType(part));
    }
    SageInterface::deleteAST(element);
    pointers.insert(pointers.end(), declarations.begin(), declarations.end());
    replaceArrays(parameter->get_type());
    SgType *type =
        SageInterface::materializeTypeWithCopyMap(parameter->get_type(), types);
    SgVariableDeclaration *pointer = buildVariableDeclaration(
        unusedName(name + "__array"), type,
        buildAssignInitializer(buildCastExp(buildVarRefExp(symbol), type),
                               type),
        body);
    pointers.push_back(pointer);
    SgInitializedName *replacement =
        SageInterface::getFirstInitializedName(pointer);
    for (SgVarRefExp *use : uses) {
      use->set_symbol(
          isSgVariableSymbol(replacement->get_symbol_from_symbol_table()));
      if (SgStatement *statement = SageInterface::getEnclosingStatement(use))
        statement->markAsModified();
    }
    for (SgNode *node : NodeQuery::querySubTree(body, V_SgOmpTaskStatement)) {
      auto *task = isSgOmpTaskStatement(node);
      for (auto *variables : {&task->get_semantic_firstprivate_variables(),
                              &task->get_semantic_private_variables()})
        std::replace(variables->begin(), variables->end(), parameter,
                     replacement);
    }
  }

  // The copies of a type with the variables for its bounds.  The type itself
  // stays, since the signature of the function can use it.
  void replaceArrays(SgType *type) {
    if (type == nullptr)
      return;
    replaceArrays(innerType(type));
    if (!hasBound(type) || types.get_copiedNodeMap().count(type) != 0)
      return;
    auto *array = isSgArrayType(type);
    SgVariableDeclaration *bound = knownBound(array);
    if (bound == nullptr)
      return;
    SgArrayType *copy =
        buildArrayType(SageInterface::materializeTypeWithCopyMap(
                           array->get_base_type(), types),
                       buildVarRefExp(bound));
    copy->set_is_variable_length_array(true);
    named.emplace(copy, writtenBound(array, false));
    variables[copy] = bound;
    types.insertCopiedNodePair(array, copy);
  }

  // The arrays of the expressions in regions
  void nameBoundsInExpressions() {
    std::vector<std::pair<SgLocatedNode *, SgArrayType *>> arrays;
    for (SgNode *node : RoseAst(body)) {
      auto *located = isSgLocatedNode(node);
      if (located == nullptr)
        continue;
      refuseDeducedBounds(located);
      if (isSgTypedefDeclaration(node) != nullptr)
        continue;
      for (const auto &member : node->returnDataMemberPointers())
        for (SgType *part = isSgType(member.first); part != nullptr;
             part = innerType(part))
          if (hasBound(part) && named.count(part) == 0)
            arrays.emplace_back(located, isSgArrayType(part));
    }
    std::stable_partition(arrays.begin(), arrays.end(), [](const auto &use) {
      return isWrittenIn(use.first, use.second);
    });
    for (const auto &[node, array] : arrays) {
      SgStatement *region = regionAround(node);
      if (region == nullptr)
        continue;
      SgVariableDeclaration *bound = knownBound(array);
      if (bound == nullptr)
        bound = boundOfOrigin(isSgExpression(node), array);
      if (bound == nullptr)
        bound = nameBoundOfExpression(node, array, region);
      if (!SageInterface::isAncestor(
              SageInterface::getFirstInitializedName(bound)->get_scope(), node))
        failPlace(region);
      variables[array] = bound;
    }
    for (const auto &use : arrays)
      replaceArrays(use.second);
  }

  // Neither the operand nor the bound can move into another function.
  void refuseDeducedBounds(SgLocatedNode *node) {
    std::vector<SgType *> written;
    if (auto *use = isSgVarRefExp(node))
      written.push_back(use->get_type());
    else
      for (const auto &member : node->returnDataMemberPointers())
        written.push_back(isSgType(member.first));
    if (std::any_of(written.begin(), written.end(), deducesBound))
      if (SgStatement *region = regionAround(node))
        failPlace(region);
  }

  SgVariableDeclaration *knownBound(SgArrayType *array) const {
    const auto variable = variables.find(array);
    if (variable != variables.end())
      return variable->second;
    const auto bound = bounds.find(writtenBound(array, true));
    return bound != bounds.end() && hasPlace(array) ? bound->second : nullptr;
  }

  SgVariableDeclaration *boundOfOrigin(SgExpression *expression,
                                       SgArrayType *array) const {
    const WrittenBound written = writtenBound(array, false);
    for (; expression != nullptr; expression = typeOrigin(expression)) {
      auto *cast = isSgCastExp(expression);
      for (SgType *type : {cast != nullptr ? cast->get_source_type() : nullptr,
                           expression->get_type()})
        for (SgType *part = type; part != nullptr; part = innerType(part)) {
          if (!hasBound(part) || part == array)
            continue;
          auto *origin = isSgArrayType(part);
          const auto declared = named.find(origin);
          if ((declared != named.end()
                   ? declared->second
                   : writtenBound(origin, false)) != written)
            continue;
          if (SgVariableDeclaration *bound = knownBound(origin))
            return bound;
        }
    }
    return nullptr;
  }

  SgStatement *regionAround(SgNode *node) {
    while (node != body && !(isSgStatement(node) != nullptr &&
                             OmpSupport::isOutlinedRegion(isSgStatement(node))))
      node = node->get_parent();
    return node != body ? isSgStatement(node) : nullptr;
  }

  [[noreturn]] static void failPlace(SgStatement *region) {
    OmpSupport::failUnsupportedClause(
        region, "a variable-length array type in this place");
  }

  // A directive can evaluate the header of its loop somewhere else.
  static bool isHeaderOfDirective(SgStatement *statement) {
    if (isSgForInitStatement(statement->get_parent()) != nullptr)
      statement = isSgStatement(statement->get_parent());
    SgNode *node = isSgForStatement(statement) != nullptr
                       ? statement
                       : statement->get_parent();
    if (isSgForStatement(node) == nullptr ||
        isSgForStatement(node)->get_loop_body() == statement)
      return false;
    while (isSgForStatement(node) != nullptr ||
           (isSgBasicBlock(node) != nullptr &&
            isSgBasicBlock(node)->get_statements().size() == 1))
      node = node->get_parent();
    switch (node->variantT()) {
    case V_SgOmpSimdStatement:
    case V_SgOmpTaskloopStatement:
    case V_SgOmpTileStatement:
    case V_SgOmpUnrollStatement:
      return true;
    default:
      return (OmpSupport::leafConstructs(node) &
              (OmpSupport::kDistribute | OmpSupport::kFor)) != 0;
    }
  }

  SgVariableDeclaration *nameBoundOfExpression(SgLocatedNode *node,
                                               SgArrayType *array,
                                               SgStatement *region) {
    auto *expression = isSgExpression(node);
    SgStatement *statement = SageInterface::getEnclosingStatement(node);
    if (!isWrittenIn(node, array) ||
        isSgOmpExecStatement(statement) != nullptr ||
        isHeaderOfDirective(statement))
      failPlace(region);
    SgStatement *position = findPosition(statement);
    count = 0;
    SgVariableDeclaration *bound = buildBound(
        "__array", nullptr, isSgScopeStatement(position->get_parent()));
    SageInterface::insertStatementBefore(position, bound);
    SgExpression *value = buildAssignOp(
        buildVarRefExp(bound),
        SageInterface::copyExpression(array->get_index()), buildLongType());
    SageInterface::insertBeforeUsingCommaOp(value, expression)
        ->set_need_paren(true);
    bounds[writtenBound(array, true)] = bound;
    return bound;
  }

  SgFunctionDefinition *definition;
  SgBasicBlock *body;
  std::set<std::string> names;
  std::vector<SgVarRefExp *> references;
  size_t count = 0;
  // The arrays that have a variable for their bound now, and what they had
  std::map<SgType *, WrittenBound> named;
  // The variables for the bounds, by the places and by the types
  std::map<WrittenBound, SgVariableDeclaration *> bounds;
  std::map<SgType *, SgVariableDeclaration *> variables;
  // The bounds of the parameters, and the pointers that replace them
  std::vector<SgVariableDeclaration *> pointers;
  SgTreeCopy types;
};

} // namespace

void OmpSupport::nameArrayBounds(SgSourceFile *file) {
  std::vector<SgFunctionDefinition *> functions;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgOmpExecStatement)) {
    auto *directive = isSgStatement(node);
    if (!isOutlinedRegion(directive) || !directive->isOutputInCodeGeneration())
      continue;
    SgFunctionDefinition *function =
        SageInterface::getEnclosingFunctionDefinition(directive);
    if (std::find(functions.begin(), functions.end(), function) ==
        functions.end())
      functions.push_back(function);
  }
  for (SgFunctionDefinition *function : functions)
    ArrayBounds(function).run();
}
