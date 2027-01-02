/**
 *  \file NonLocalDecls.cc
 *
 *  \brief This preprocessing phase collects local function
 *  declarations into a to-be-outlined basic block.
 */
#include "sage3basic.h"

#include <algorithm>
#include <set>

#include "ASTtools.hh"
#include "Outliner.hh"
#include "Preprocess.hh"
#include "sageBuilder.h"

using Ownership = SageBuilder::function_declaration_ownership;

static void copyDefaultArguments(SgFunctionDeclaration *source,
                                 SgFunctionDeclaration *target) {
  const SgFunctionParameterList *list = ASTtools::writtenParameters(source);
  if (list == nullptr)
    list = source->get_parameterList();
  const auto &written = list->get_args();
  if (std::none_of(written.begin(), written.end(), [](const auto *parameter) {
        return parameter->get_initializer() != nullptr;
      }))
    return;
  // Variables are replaced in the block, and not in the written signature.
  Outliner::forgetWrittenSignature(target);
  const auto &parameters = target->get_parameterList()->get_args();
  ROSE_ASSERT(written.size() == parameters.size());
  for (size_t i = 0; i < written.size(); ++i) {
    if (written[i]->get_initializer() == nullptr ||
        parameters[i]->get_initializer() != nullptr)
      continue;
    auto *value = isSgInitializer(
        SageInterface::copyExpression(written[i]->get_initializer()));
    parameters[i]->set_initializer(value);
    value->set_parent(parameters[i]);
  }
}

// Declares a function of another block again, with its default arguments. A
// function whose scope is that block doesn't exist outside of it, so it gets a
// new declaration here.
static void redeclare(SgFunctionDeclaration *prototype,
                      const SgBasicBlock *owner, SgBasicBlock *block) {
  auto *function =
      isSgFunctionDeclaration(prototype->get_firstNondefiningDeclaration());
  SgFunctionDeclaration *declaration = nullptr;
  if (function->get_scope() != owner) {
    declaration = SageBuilder::buildNondefiningFunctionDeclaration(
        Ownership::sourceLexicalRedeclarationIn(block, function), function,
        function->get_scope());
    copyDefaultArguments(prototype, declaration);
  } else {
    declaration = SageBuilder::buildNondefiningFunctionDeclaration(
        Ownership::sourceLexicalIn(block), function->get_name(),
        function->get_type()->get_return_type(),
        SageInterface::deepCopy(function->get_parameterList()), block);
    auto *symbol =
        isSgFunctionSymbol(declaration->get_symbol_from_symbol_table());
    ROSE_ASSERT(symbol != nullptr);
    for (SgNode *node : NodeQuery::querySubTree(block, V_SgFunctionRefExp)) {
      SgFunctionRefExp *reference = isSgFunctionRefExp(node);
      if (reference->get_symbol()->get_declaration() == function)
        reference->set_symbol(symbol);
    }
  }
  declaration->set_asm_name(function->get_asm_name());
  // A caller has to know attributes that change how the function is called.
  declaration->get_declarationModifier() = prototype->get_declarationModifier();
  declaration->get_functionModifier() = prototype->get_functionModifier();
  SageInterface::copyAttributes(prototype, declaration);
  SgStatementPtrList &statements = block->get_statements();
  ROSE_ASSERT(statements.back() == declaration);
  std::rotate(statements.begin(), statements.end() - 1, statements.end());
}

void Outliner::Preprocess::gatherNonLocalDecls(SgBasicBlock *b) {
  ROSE_ASSERT(b != nullptr);
  std::set<SgDeclarationStatement *> used;
  for (SgNode *node : NodeQuery::querySubTree(b, V_SgFunctionRefExp))
    used.insert(isSgFunctionRefExp(node)
                    ->get_symbol()
                    ->get_declaration()
                    ->get_firstNondefiningDeclaration());
  // An outlined block loses the prototypes in the blocks around it.
  for (SgNode *node = b->get_parent(); node != nullptr;
       node = node->get_parent()) {
    auto *around = isSgBasicBlock(node);
    if (around == nullptr)
      continue;
    const auto visit = [&](SgStatement *statement) {
      auto *function = isSgFunctionDeclaration(statement);
      if (function != nullptr &&
          used.erase(function->get_firstNondefiningDeclaration()) != 0)
        redeclare(function, around, b);
    };
    for (SgStatement *statement : around->get_statements()) {
      visit(statement);
      if (auto *group = isSgDeclarationGroupStatement(statement))
        for (SgDeclarationStatement *member : group->get_declarations())
          visit(member);
    }
  }
}
