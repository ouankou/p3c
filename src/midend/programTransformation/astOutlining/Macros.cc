// Macros in outlined code
//
//   int f(void) {
//   #define STEP 3
//   #pragma omp parallel
//     {
//   #define COUNT 5
//       g(STEP * COUNT);
//     }
//     return COUNT;
//   }
//
// An outlined function has another place, often in another file, where names of
// macros can mean something else, or nothing.
#include "sage3basic.h"

#include "ASTtools.hh"
#include "AstProcessing.h"
#include "Outliner.hh"

#include <algorithm>
#include <set>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

namespace {

// A line or a pragma that changes what the preprocessor does with the code
// behind it
using Change = std::variant<PreprocessingInfo *, SgPragmaDeclaration *>;

bool savesMacro(const SgPragmaDeclaration *pragma) {
  std::istringstream text(pragma->get_pragma()->get_pragma());
  std::string name;
  std::getline(text >> std::ws, name, '(');
  name.erase(name.find_last_not_of(" \t") + 1);
  return name == "push_macro" || name == "pop_macro";
}

// Finds these changes in a region, in the order of the source.
class PreprocessorChanges : public AstPrePostProcessing {
public:
  explicit PreprocessorChanges(SgStatement *region) : p_region(region) {
    traverse(region);
  }

  std::vector<Change> changes;

private:
  void preOrderVisit(SgNode *node) override {
    if (node != p_region)
      collect(node, PreprocessingInfo::before);
    auto *pragma = isSgPragmaDeclaration(node);
    if (pragma != nullptr && savesMacro(pragma))
      changes.push_back(pragma);
  }
  void postOrderVisit(SgNode *node) override {
    collect(node, PreprocessingInfo::inside);
    if (node != p_region)
      collect(node, PreprocessingInfo::after);
  }

  void collect(SgNode *node, PreprocessingInfo::RelativePositionType position) {
    auto *located = isSgLocatedNode(node);
    if (located == nullptr ||
        located->getAttachedPreprocessingInfo() == nullptr)
      return;
    for (PreprocessingInfo *record : *located->getAttachedPreprocessingInfo())
      if (record->getRelativePosition() == position &&
          (record->getTypeOfDirective() ==
               PreprocessingInfo::CpreprocessorDefineDeclaration ||
           record->getTypeOfDirective() ==
               PreprocessingInfo::CpreprocessorUndefDeclaration ||
           record->getTypeOfDirective() ==
               PreprocessingInfo::CpreprocessorLineDeclaration))
        changes.push_back(record);
  }

  SgStatement *p_region;
};

// Writes what macros stand for if other functions can't use them.
void expandMacros(SgNode *root, std::set<SgNode *> &variables) {
  std::set<SgMacroExpansionExp *> macros;
  std::vector<SgInitializedName *> used;
  for (SgNode *node : ASTtools::writtenNodes(root)) {
    auto *macro = isSgMacroExpansionExp(node);
    if (macro != nullptr && macro->get_uses_temporary_macro())
      macros.insert(macro);
    if (auto *use = isSgVarRefExp(node))
      used.push_back(use->get_symbol()->get_declaration());
  }
  for (SgMacroExpansionExp *macro : macros)
    SageInterface::expandMacro(macro);
  // An outlined function can declare a pointer to a variable, or a copy of it.
  for (SgInitializedName *variable : used)
    if (variables.insert(variable).second)
      expandMacros(variable, variables);
}

bool isMemberScope(const SgNode *scope) {
  return isSgClassDefinition(scope) != nullptr ||
         isSgNamespaceDefinitionStatement(scope) != nullptr;
}

// Whether code outside of a class or namespace writes its name in front of a
// name that the expression has
bool namesMember(SgExpression *expression) {
  const auto isMember = [](SgDeclarationStatement *declaration) {
    return isMemberScope(declaration->get_scope());
  };
  for (SgNode *node : ASTtools::writtenNodes(expression)) {
    SgNode *use = node;
    while (isSgMacroExpansionExp(use->get_parent()) != nullptr)
      use = use->get_parent();
    auto *access = isSgBinaryOp(use->get_parent());
    const bool has_object =
        (isSgDotExp(access) != nullptr || isSgArrowExp(access) != nullptr) &&
        access->get_rhs_operand() == use;
    auto *enumerator = isSgEnumVal(node);
    if (enumerator != nullptr && isMember(enumerator->get_declaration()))
      return true;
    for (const auto &member : node->returnDataMemberPointers()) {
      auto *symbol = isSgSymbol(member.first);
      if (symbol != nullptr && !has_object &&
          isMemberScope(symbol->get_scope()))
        return true;
      auto *type = isSgType(member.first);
      if (type != nullptr && ASTtools::namesDeclaration(type, isMember))
        return true;
    }
  }
  return false;
}

// The text of a macro can't say which class or namespace its names belong to.
void expandMacrosWithMembers(SgStatement *region) {
  bool is_in_member = false;
  for (SgNode *node = region; node != nullptr && !is_in_member;
       node = node->get_parent()) {
    auto *function = isSgFunctionDeclaration(node);
    is_in_member =
        isMemberScope(function != nullptr ? function->get_scope() : node);
  }
  if (!is_in_member)
    return;
  std::vector<SgMacroExpansionExp *> macros;
  for (SgNode *node : ASTtools::writtenNodes(region)) {
    auto *macro = isSgMacroExpansionExp(node);
    if (macro != nullptr && namesMember(macro))
      macros.push_back(macro);
  }
  for (SgMacroExpansionExp *macro : macros)
    SageInterface::expandMacro(macro);
}

// The code behind the region can use macros of the region.
void moveChanges(SgStatement *region) {
  const PreprocessorChanges found(region);
  if (found.changes.empty())
    return;
  SgStatement *place = region;
  while (isSgBasicBlock(place->get_parent()) == nullptr &&
         (isSgBasicBlock(place) != nullptr ||
          !SageInterface::isBodyStatement(place)))
    place = isSgStatement(place->get_parent());
  auto *block = isSgBasicBlock(place->get_parent());
  if (block == nullptr)
    block = SageInterface::makeSingleStatementBodyToBlock(place);

  AttachedPreprocessingInfoType records;
  for (const Change &change : found.changes) {
    if (auto *record = std::get_if<PreprocessingInfo *>(&change)) {
      (*record)->getAttachedOwner()->detachPreprocessingInfo(*record);
      (*record)->setAsTransformation();
      records.push_back(*record);
      continue;
    }
    auto *pragma = std::get<SgPragmaDeclaration *>(change);
    SageInterface::detachStatement(pragma);
    SageInterface::insertStatementAfter(place, pragma);
    SageInterface::pastePreprocessingInfo(pragma, PreprocessingInfo::before,
                                          records);
    records.clear();
    place = pragma;
  }
  if (records.empty())
    return;
  const SgStatementPtrList &statements = block->get_statements();
  const auto next = std::find(statements.begin(), statements.end(), place) + 1;
  if (next != statements.end()) {
    SageInterface::pastePreprocessingInfo(*next, PreprocessingInfo::before,
                                          records);
    return;
  }
  // The other lines at the end of the block
  AttachedPreprocessingInfoType end;
  SageInterface::cutPreprocessingInfo(block, PreprocessingInfo::inside, end);
  SageInterface::pastePreprocessingInfo(block, PreprocessingInfo::inside,
                                        records);
  SageInterface::pastePreprocessingInfo(block, PreprocessingInfo::inside, end);
}

} // namespace

void Outliner::separateMacros(const std::vector<SgStatement *> &regions) {
  std::set<SgNode *> variables;
  for (SgFunctionDefinition *function : ASTtools::outermostFunctions(regions))
    expandMacros(function, variables);
  for (SgStatement *region : regions) {
    expandMacrosWithMembers(region);
    moveChanges(region);
  }
}
