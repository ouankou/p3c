#include "sage3basic.h"

#include "openmpVariantFunctions.h"

#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <string>

namespace {

using Functions = std::vector<SgFunctionDeclaration *>;

[[noreturn]] void fail(const std::string &message) {
  std::cerr << message << '\n';
  ROSE_ABORT();
}

// The position of a pragma is that of what follows it.
unsigned positionOf(const SgLocatedNode *node) {
  const Sg_File_Info *start = node->get_startOfConstruct();
  ROSE_ASSERT(start != nullptr);
  return start->get_source_sequence_number();
}

bool isVariant(const SgFunctionDeclaration *function,
               const std::vector<VariantRegion> &regions) {
  const unsigned position = positionOf(function);
  return std::any_of(regions.begin(), regions.end(),
                     [position](const VariantRegion &region) {
                       return positionOf(region.begin) <= position &&
                              position < positionOf(region.end);
                     });
}

std::string sourceName(const SgFunctionDeclaration *function) {
  return function->get_repeated_definition_number().has_value()
             ? function->get_repeated_definition_name().getString()
             : function->get_name().getString();
}

// Connects the definition with a function that isn't defined yet.
void setFunction(SgFunctionDeclaration *definition,
                 SgFunctionDeclaration *function, const Functions &all) {
  definition->set_firstNondefiningDeclaration(function);
  definition->set_name(function->get_name());
  for (SgFunctionDeclaration *declaration : all)
    if (declaration->get_firstNondefiningDeclaration() == function)
      declaration->set_definingDeclaration(definition);
  function->set_definingDeclaration(definition);
}

SgFunctionDeclaration *functionOf(const SgFunctionDeclaration *definition) {
  auto *function =
      isSgFunctionDeclaration(definition->get_firstNondefiningDeclaration());
  ROSE_ASSERT(function != nullptr && function != definition);
  return function;
}

// The name means `base` instead of `variant`.
void exchange(SgFunctionDeclaration *variant, SgFunctionDeclaration *base,
              const Functions &all) {
  SgFunctionDeclaration *function = functionOf(variant);
  setFunction(variant, functionOf(base), all);
  setFunction(base, function, all);
  variant->set_repeated_definition_name(base->get_repeated_definition_name());
  variant->set_repeated_definition_number(
      base->get_repeated_definition_number());
  base->set_repeated_definition_name("");
  base->set_repeated_definition_number(std::nullopt);
}

// The name means a function that isn't defined in the program.
void separate(SgFunctionDeclaration *variant, const Functions &all) {
  SgFunctionDeclaration *function = functionOf(variant);
  for (SgFunctionDeclaration *declaration : all)
    if (declaration->get_firstNondefiningDeclaration() == function)
      declaration->set_definingDeclaration(nullptr);
  const std::string name = variant->get_name().getString();
  variant->set_repeated_definition_name(name);
  variant->set_repeated_definition_number(1);
  variant->set_name(name + "$definition_1");
  setFunction(
      variant,
      SageBuilder::buildNondefiningFunctionDeclaration(
          SageBuilder::function_declaration_ownership::semanticAuxiliary(),
          variant, variant->get_scope()),
      all);
}

} // namespace

void separateVariants(SgSourceFile *file,
                      const std::vector<VariantRegion> &regions) {
  for (const VariantRegion &region : regions)
    if (SageInterface::getEnclosingProcedure(region.begin) != nullptr ||
        SageInterface::getEnclosingProcedure(region.end) != nullptr)
      fail("REX_CFE_OMP_INVARIANT[variant-declaration-scope]: begin/end "
           "declare variant must separate declarations, not occur inside a "
           "function");
  if (!file->get_C_only())
    return;

  Functions all;
  std::map<std::string, Functions> definitions;
  for (SgNode *node : NodeQuery::querySubTree(file->get_globalScope(),
                                              V_SgFunctionDeclaration)) {
    auto *function = isSgFunctionDeclaration(node);
    all.push_back(function);
    if (function->get_definition() != nullptr)
      definitions[sourceName(function)].push_back(function);
  }
  for (const auto &[name, functions] : definitions) {
    Functions bases;
    for (SgFunctionDeclaration *function : functions)
      if (!isVariant(function, regions))
        bases.push_back(function);
    if (bases.size() > 1)
      fail("REX_OMP_AST_INVARIANT[repeated-definition]: '" + name +
           "' has several definitions that aren't variants");
    const auto first = std::find_if(
        functions.begin(), functions.end(),
        [](const SgFunctionDeclaration *function) {
          return !function->get_repeated_definition_number().has_value();
        });
    if (first == functions.end())
      continue;
    if (bases.empty())
      separate(*first, all);
    else if (bases.front() != *first)
      exchange(*first, bases.front(), all);
  }
  SgNode::clearGlobalMangledNameMap();
}
