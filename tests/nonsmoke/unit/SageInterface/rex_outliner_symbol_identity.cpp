#include "Outliner.hh"
#include "VarSym.hh"
#include "rose.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

int main(int argc, char **argv) {
  if (argc == 2 && std::string(argv[1]) == "--missing-symbol") {
    auto *file =
        SageBuilder::buildGeneratedSourceFile("rex_missing_symbol.cpp");
    std::unique_ptr<SgProject> project(file->get_project());
    auto *scope = file->get_globalScope();
    auto *declaration = SageBuilder::buildVariableDeclaration(
        "missing", SageBuilder::buildIntType(), nullptr, scope);
    SageInterface::appendStatement(declaration, scope);
    auto *symbol = declaration->get_variables()
                       .front()
                       ->search_for_symbol_from_symbol_table();
    ROSE_ASSERT(symbol != nullptr);
    scope->remove_symbol(symbol);
    delete symbol;
    ASTtools::VarSymSet_t symbols;
    ASTtools::collectDefdVarSyms(scope, symbols);
    return 0;
  }

  std::unique_ptr<SgProject> project(frontend(argc, argv));
  ROSE_ASSERT(project != nullptr);
  SgFunctionDefinition *definition = nullptr;
  for (SgNode *node :
       NodeQuery::querySubTree(project.get(), V_SgFunctionDefinition)) {
    auto *candidate = isSgFunctionDefinition(node);
    if (candidate->get_declaration()->get_name() == "rex_symbol_identity")
      definition = candidate;
  }
  ROSE_ASSERT(definition != nullptr);
  ASTtools::VarSymSet_t references;
  ASTtools::collectRefdVarSyms(definition, references);
  ROSE_ASSERT(references.size() == 4);
  std::set<SgInitializedName *> shadows;
  for (auto *symbol : references) {
    ROSE_ASSERT(!symbol->get_declaration()->get_is_predefined_identifier());
    if (symbol->get_name() == "value")
      shadows.insert(symbol->get_declaration());
  }
  ROSE_ASSERT(shadows.size() == 2);
  ASTtools::VarSymSet_t declarations;
  ASTtools::collectDefdVarSyms(definition, declarations);
  ROSE_ASSERT(declarations.size() == 2);
  for (auto *symbol : declarations)
    ROSE_ASSERT(references.count(symbol) == 1);
  unsigned predefined = 0;
  for (SgNode *node : NodeQuery::querySubTree(definition, V_SgVarRefExp)) {
    auto *symbol = isSgVarRefExp(node)->get_symbol();
    if (symbol->get_declaration()->get_is_predefined_identifier())
      ++predefined;
  }
  ROSE_ASSERT(predefined == 4);

  auto *target = SageBuilder::buildBasicBlock();
  SageInterface::appendStatement(target, definition->get_body());
  auto *scope = SageInterface::getGlobalScope(definition);
  ROSE_ASSERT(scope != nullptr);
  auto *parameter =
      definition->get_declaration()->get_parameterList()->get_args().front();
  auto *parameterSymbol =
      isSgVariableSymbol(parameter->search_for_symbol_from_symbol_table());
  ROSE_ASSERT(parameterSymbol != nullptr);
  SageInterface::appendStatement(
      SageBuilder::buildAssignStatement(
          SageBuilder::buildVarRefExp(parameterSymbol),
          SageBuilder::buildIntVal(7)),
      target);
  ASTtools::VarSymSet_t captures;
  captures.insert(parameterSymbol);
  std::set<SgInitializedName *> restoration;
  Outliner::OutlinedLocalTypeTemplatePlan typePlan;
  Outliner::OutlinedFunctionParameterBindings parameterBindings;
  auto *outlined = Outliner::generateFunction(
      target, "rex_source_constructed_before_copy", captures, captures,
      restoration, nullptr, scope, typePlan, parameterBindings);
  SgFunctionDeclaration *sourceCall = nullptr;
  Outliner::insert(outlined, scope, target, sourceCall);
  ROSE_ASSERT(sourceCall != nullptr && sourceCall->get_scope() == scope &&
              sourceCall->get_parent() == scope &&
              sourceCall == outlined->get_firstNondefiningDeclaration() &&
              sourceCall->get_definingDeclaration() == outlined);

  // The separate file is a copy of the source file as it is then.
  std::map<std::string, SgInitializedName *> variables;
  for (auto *statement : scope->get_declarations()) {
    auto *declaration = isSgVariableDeclaration(statement);
    if (declaration != nullptr && !declaration->get_declarationModifier()
                                       .get_storageModifier()
                                       .isExtern())
      for (auto *variable : declaration->get_variables())
        ROSE_ASSERT(
            variables.emplace(variable->get_name().getString(), variable)
                .second);
  }
  SgInitializedName *shared = variables.at("shared");
  SgInitializedName *constant = variables.at("constant");
  ROSE_ASSERT(shared->get_initializer() == nullptr &&
              constant->get_initializer() != nullptr);
  std::map<SgInitializedName *, SgAssignInitializer *> initializers;
  for (SgInitializedName *variable : {shared, constant}) {
    SgInitializer *previous = variable->get_initializer();
    auto *initializer = SageBuilder::buildAssignInitializer(
        SageBuilder::buildIntVal(107), SageBuilder::buildIntType());
    variable->set_initializer(initializer);
    initializer->set_parent(variable);
    initializers[variable] = initializer;
    if (previous != nullptr) {
      previous->set_parent(nullptr);
      SageInterface::discardAST(previous);
    }
  }
  auto *source = SageInterface::getEnclosingSourceFile(target);
  std::vector<SgFunctionDeclaration *> functions{outlined};
  auto *library = Outliner::copySourceFile(
      source, "rex_outliner_symbol_identity_lib.cpp", functions, false);
  ROSE_ASSERT(library != nullptr && library != source);
  ROSE_ASSERT(functions.size() == 1 && functions.front() != outlined &&
              functions.front()->get_definition() != nullptr &&
              functions.front()->get_name() == outlined->get_name() &&
              SageInterface::getEnclosingSourceFile(functions.front()) ==
                  library);
  const auto findCopy = [&](SgInitializedName *variable) {
    auto *symbol = library->get_globalScope()->lookup_variable_symbol(
        variable->get_name());
    ROSE_ASSERT(symbol != nullptr && symbol->get_declaration() != variable);
    ROSE_ASSERT(variable->get_initializer() == initializers.at(variable));
    return symbol->get_declaration();
  };
  auto *copiedInitializer =
      isSgAssignInitializer(findCopy(constant)->get_initializer());
  ROSE_ASSERT(copiedInitializer != nullptr &&
              copiedInitializer != initializers.at(constant));
  auto *copiedValue = isSgIntVal(copiedInitializer->get_operand_i());
  ROSE_ASSERT(copiedValue != nullptr && copiedValue->get_value() == 107);
  // Only one of the files can define a variable that both use.
  SgInitializedName *declared = findCopy(shared);
  ROSE_ASSERT(declared->get_initializer() == nullptr &&
              declared->get_declaration()
                  ->get_declarationModifier()
                  .get_storageModifier()
                  .isExtern());

  Outliner::removeOutlinedFunctions(scope, {outlined});
  for (SgNode *node : NodeQuery::querySubTree(scope, V_SgFunctionDeclaration))
    ROSE_ASSERT(isSgFunctionDeclaration(node)->get_name() !=
                functions.front()->get_name());
  AstTests::runAllTests(project.get());
  return 0;
}
