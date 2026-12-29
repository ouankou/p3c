// A variable can have a type without a name:
//   struct { int value; } token = {next()};
// The parameters of outlined functions need the name of the type, and so does
// the file for the device: only that file could define what it declares with an
// unnamed type.
#include "sage3basic.h"

#include "omp_lowering.h"

#include <set>
#include <string>

namespace {

template <class Declaration>
void setName(Declaration *type, const SgName &name) {
  SgScopeStatement *scope = type->get_scope();
  SgSymbol *symbol = type->get_symbol_from_symbol_table();
  ASSERT_not_null(symbol);
  scope->remove_symbol(symbol);
  for (SgDeclarationStatement *part : {type->get_firstNondefiningDeclaration(),
                                       type->get_definingDeclaration()})
    if (auto *declaration = dynamic_cast<Declaration *>(part)) {
      declaration->set_name(name);
      declaration->set_isUnNamed(false);
      declaration->set_isModified(true);
    }
  scope->insert_symbol(name, symbol);
}

// In C++, a name has one meaning in the whole program.
void nameType(SgDeclarationStatement *type, SgInitializedName *variable,
              const std::string &suffix) {
  std::string name;
  int count = 0;
  do
    name = variable->get_name().getString() + "__type__" +
           std::to_string(++count) + "__" + suffix;
  while (SageInterface::lookupSymbolInParentScopes(name, type->get_scope()) !=
         nullptr);
  if (auto *record = isSgClassDeclaration(type))
    setName(record, name);
  else
    setName(isSgEnumDeclaration(type), name);
}

} // namespace

SgDeclarationStatement *OmpSupport::getUnnamedType(SgType *type) {
  auto *named = isSgNamedType(type->stripType(
      SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_REFERENCE_TYPE |
      SgType::STRIP_RVALUE_REFERENCE_TYPE | SgType::STRIP_POINTER_TYPE |
      SgType::STRIP_ARRAY_TYPE | SgType::STRIP_DECLTYPE_TYPE));
  if (named == nullptr)
    return nullptr;
  SgDeclarationStatement *declaration =
      named->get_declaration()->get_definingDeclaration();
  auto *record = isSgClassDeclaration(declaration);
  auto *enumeration = isSgEnumDeclaration(declaration);
  return (record != nullptr && record->get_isUnNamed()) ||
                 (enumeration != nullptr && enumeration->get_isUnNamed())
             ? declaration
             : nullptr;
}

void OmpSupport::nameVariableTypes(SgSourceFile *file, bool has_target) {
  std::set<SgInitializedName *> used;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgOmpExecStatement)) {
    if (isOutlinedRegion(isSgStatement(node)))
      for (SgNode *use : NodeQuery::querySubTree(node, V_SgVarRefExp))
        used.insert(isSgVarRefExp(use)->get_symbol()->get_declaration());
  }

  std::string suffix;
  if (SageInterface::is_Cxx_language())
    suffix =
        std::to_string(std::hash<std::string>()(file->getFileName())) + "__";
  const int physical_file = file->get_file_info()->get_physical_file_id();
  std::set<SgDeclarationStatement *> types;
  std::set<SgVariableDeclaration *> source_variables;
  if (has_target)
    source_variables = findVariablesNeedingSource(file);
  std::vector<std::pair<SgVariableDeclaration *, SgDeclarationStatement *>>
      variables;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgVariableDeclaration)) {
    auto *declaration = isSgVariableDeclaration(node);
    if (isSgClassDefinition(declaration->get_scope()) != nullptr ||
        SageInterface::getEnclosingFunctionDefinition(declaration) != nullptr ||
        declaration->get_file_info()->get_physical_file_id() != physical_file)
      continue;
    SgInitializedName *variable = declaration->get_variables().front();
    SgDeclarationStatement *type = getUnnamedType(variable->get_type());
    // The members of an anonymous union are names of the scope around it.
    if (type == nullptr || variable->get_name().is_null() ||
        isSgVariableDeclaration(type->get_parent()) == nullptr)
      continue;
    variables.emplace_back(declaration, type);
    if (used.count(variable) != 0 || source_variables.count(declaration) != 0)
      types.insert(type);
  }
  for (const auto &[declaration, type] : variables) {
    if (types.count(type) == 0)
      continue;
    // Such a variable belongs to its file as long as its type has no name.
    const bool is_local = SageInterface::is_Cxx_language() &&
                          !SageInterface::isExtern(declaration);
    for (SgDeclarationStatement *statement :
         {static_cast<SgDeclarationStatement *>(declaration),
          static_cast<SgDeclarationStatement *>(
              getVariableGroup(declaration))}) {
      if (statement == nullptr)
        continue;
      statement->set_isModified(true);
      if (is_local)
        SageInterface::setStatic(statement);
    }
  }
  for (SgDeclarationStatement *type : types)
    nameType(
        type,
        isSgVariableDeclaration(type->get_parent())->get_variables().front(),
        suffix);
}
