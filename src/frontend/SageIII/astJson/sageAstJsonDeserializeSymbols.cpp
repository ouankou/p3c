#include "sageAstJsonPrivate.h"

namespace Rose {
namespace AstJson {

void validateNamespaceSymbolKey(const SgName &entry_name, SgNode *basis) {
  auto *declaration = isSgNamespaceDeclarationStatement(basis);
  auto *alias = isSgNamespaceAliasDeclarationStatement(basis);
  if (declaration == nullptr && alias == nullptr) {
    throw std::runtime_error("AST JSON namespace symbol has invalid basis");
  }
  const SgName name =
      alias != nullptr ? alias->get_name() : declaration->get_name();
  if (entry_name != name) {
    throw std::runtime_error("AST JSON namespace symbol key contradicts its "
                             "typed declaration basis");
  }
}

VariantT symbolVariantFromJsonKind(const std::string &kind) {
  static const std::pair<const char *, VariantT> variants[] = {
      {"SgAliasSymbol", V_SgAliasSymbol},
      {"SgClassSymbol", V_SgClassSymbol},
      {"SgEnumFieldSymbol", V_SgEnumFieldSymbol},
      {"SgEnumSymbol", V_SgEnumSymbol},
      {"SgFunctionSymbol", V_SgFunctionSymbol},
      {"SgLabelSymbol", V_SgLabelSymbol},
      {"SgMemberFunctionSymbol", V_SgMemberFunctionSymbol},
      {"SgNamespaceSymbol", V_SgNamespaceSymbol},
      {"SgNonrealSymbol", V_SgNonrealSymbol},
      {"SgTemplateClassSymbol", V_SgTemplateClassSymbol},
      {"SgTemplateFunctionSymbol", V_SgTemplateFunctionSymbol},
      {"SgTemplateMemberFunctionSymbol", V_SgTemplateMemberFunctionSymbol},
      {"SgTemplateSymbol", V_SgTemplateSymbol},
      {"SgTemplateTypedefSymbol", V_SgTemplateTypedefSymbol},
      {"SgTemplateVariableSymbol", V_SgTemplateVariableSymbol},
      {"SgTypedefSymbol", V_SgTypedefSymbol},
      {"SgVariableSymbol", V_SgVariableSymbol},
  };
  for (const auto &[name, variant] : variants) {
    if (kind == name)
      return variant;
  }
  throw std::runtime_error("AST JSON symbol kind is unsupported: " + kind);
}

namespace {
template <class Symbol, class Basis>
std::function<SgSymbol *()> symbolWithBasis(Basis *basis) {
  if (basis == nullptr)
    throw std::runtime_error("AST JSON symbol has an incompatible basis node");
  return [basis] { return new Symbol(basis); };
}

} // namespace

SgScopeStatement *labelSymbolScopeForBasis(SgNode *basis) {
  if (SgLabelStatement *label = isSgLabelStatement(basis)) {
    if (label->get_scope() != nullptr) {
      return label->get_scope();
    }
  }
  for (SgNode *current = basis; current != nullptr;
       current = current->get_parent()) {
    if (SgFunctionDefinition *function = isSgFunctionDefinition(current)) {
      return function;
    }
  }
  return nullptr;
}

static SgLabelSymbol *labelSymbolForExactBasis(SgNode *basis) {
  SgScopeStatement *scope = labelSymbolScopeForBasis(basis);
  if (scope == nullptr)
    throw std::runtime_error("AST JSON label reference has no exact scope");
  SgSymbolTable *table = scope->get_symbol_table();
  ASSERT_not_null(table);
  SgLabelSymbol *symbol = nullptr;
  for (SgSymbol *entry : table->find_symbols_with_exact_basis(basis)) {
    ROSE_ASSERT(entry != nullptr && entry->get_symbol_basis() == basis &&
                entry->get_parent() == table && table->exists(entry));
    auto *candidate = isSgLabelSymbol(entry);
    if (candidate == nullptr)
      continue;
    if (symbol != nullptr)
      throw std::runtime_error(
          "AST JSON label reference has duplicate typed bindings");
    symbol = candidate;
  }
  if (symbol == nullptr) {
    throw std::runtime_error(
        "AST JSON label reference basis differs from its symbol binding");
  }
  return symbol;
}

SgSymbol *symbolFromJson(const JsonValue &json, const NodeMap &nodes) {
  const uint64_t declaration_id =
      json.requiredNonnegativeNodeId("symbol_declaration");
  if (declaration_id == 0) {
    return createExternalSymbolFromJson(json, nodes, nullptr);
  }
  const VariantT expected_kind =
      symbolVariantFromJsonKind(json.requiredString("symbol_kind"));

  SgNode *basis = nodeById(nodes, declaration_id);
  SgSymbol *symbol = nullptr;
  if (expected_kind == V_SgLabelSymbol) {
    symbol = labelSymbolForExactBasis(basis);
  } else if (SgInitializedName *name = isSgInitializedName(basis)) {
    SgScopeStatement *scope = name->get_scope();
    if (scope != nullptr)
      symbol = scope->find_symbol_from_declaration(name);
  } else if (SgDeclarationStatement *decl = isSgDeclarationStatement(basis)) {
    SgScopeStatement *scope = decl->get_scope();
    if (scope != nullptr)
      symbol = scope->find_symbol_from_declaration(decl);
  }
  if (symbol != nullptr) {
    if (symbolBasis(symbol) != basis || symbol->variantT() != expected_kind ||
        symbolName(symbol) != json.requiredString("symbol_name")) {
      throw std::runtime_error(
          "AST JSON internal symbol record disagrees with its exact typed "
          "binding");
    }
    return symbol;
  }

  std::ostringstream message;
  message << "AST JSON internal symbol reference has no exact restored "
             "symbol-table binding";
  message << " kind=" << json.requiredString("symbol_kind");
  message << " name=" << json.requiredString("symbol_name");
  message << " basis=" << basis->sage_class_name();
  message << " basis_id=" << declaration_id;
  throw std::runtime_error(message.str());
}

static SgSymbol *
findConstructedExactSymbolBinding(const JsonValue &json, const NodeMap &nodes,
                                  SgSymbolTable *local_table = nullptr) {
  if (json.kind == JsonValue::Kind::Null) {
    return nullptr;
  }
  if (json.kind != JsonValue::Kind::Object) {
    throw std::runtime_error(
        "AST JSON exact symbol reference is neither null nor an object");
  }

  const JsonValue &symbol_json = json.at("symbol");
  const std::string expected_kind = symbol_json.requiredString("symbol_kind");
  const VariantT expected_variant = symbolVariantFromJsonKind(expected_kind);
  const std::string expected_basis_name =
      symbol_json.requiredString("symbol_name");
  const uint64_t basis_id =
      symbol_json.requiredNonnegativeNodeId("symbol_declaration");
  const auto *local = json.find("binding_local");
  const uint64_t scope_id =
      local != nullptr ? 0 : json.requiredNonnegativeNodeId("binding_scope");
  if (local != nullptr && (!local->asBool() || local_table == nullptr ||
                           json.find("binding_scope") != nullptr))
    throw std::runtime_error(
        "AST JSON alias local binding has no exact receiver");
  if (local == nullptr && scope_id == 0) {
    throw std::runtime_error(
        "AST JSON exact symbol reference has a null binding scope");
  }
  auto basis = nodes.find(basis_id);
  SgNode *expected_basis = basis != nodes.end() ? basis->second : nullptr;
  if (basis_id == 0) {
    const JsonValue *external_function = symbol_json.find("external_function");
    const JsonValue *external_class = symbol_json.find("external_class");
    if ((external_function != nullptr) + (external_class != nullptr) != 1) {
      throw std::runtime_error(
          "AST JSON exact external symbol requires one declaration basis");
    }
    if (external_function != nullptr) {
      SgFunctionDeclaration *function =
          restoredExternalFunctionFromJson(*external_function);
      expected_basis = function != nullptr
                           ? function->get_firstNondefiningDeclaration()
                           : nullptr;
    } else {
      expected_basis = restoredExternalClassFromJson(*external_class);
    }
  }
  const SgName binding_name = json.requiredName("binding_name");
  if (expected_basis == nullptr ||
      (local == nullptr && nodes.count(scope_id) == 0))
    return nullptr;
  SgScopeStatement *scope = local != nullptr
                                ? isSgScopeStatement(local_table->get_parent())
                                : nodeByIdAs<SgScopeStatement>(nodes, scope_id);
  if (scope == nullptr)
    throw std::runtime_error(
        "AST JSON exact symbol has no typed binding scope");
  SgSymbolTable *table =
      local != nullptr ? local_table : scope->get_symbol_table();
  if (table == nullptr || table->get_table() == nullptr) {
    throw std::runtime_error(
        "AST JSON exact symbol binding scope has no restored symbol table");
  }

  SgSymbol *result = nullptr;
  size_t matches = 0;
  for (const auto &entry : *table->get_table()) {
    SgSymbol *candidate = entry.second;
    if (entry.first != binding_name || candidate == nullptr ||
        candidate->variantT() != expected_variant) {
      continue;
    }
    const SgNode *candidate_basis = symbolBasis(candidate);
    if (candidate_basis == expected_basis &&
        symbolName(candidate) == expected_basis_name) {
      result = candidate;
      ++matches;
    }
  }
  if (matches > 1) {
    std::ostringstream message;
    message << "AST JSON failed to restore one exact symbol binding";
    message << " scope=" << scope->sage_class_name();
    message << " name=" << binding_name.getString();
    message << " kind=" << expected_kind;
    message << " basis_name=" << expected_basis_name;
    message << " matches=" << matches;
    throw std::runtime_error(message.str());
  }
  return result;
}

bool exactSymbolBindingDependenciesReady(const JsonValue &json,
                                         const NodeMap &nodes) {
  return json.kind == JsonValue::Kind::Null ||
         findConstructedExactSymbolBinding(json, nodes) != nullptr;
}

SgSymbol *exactBoundSymbolFromJson(const JsonValue &json, const NodeMap &nodes,
                                   SgSymbolTable *local_table) {
  SgSymbol *symbol =
      findConstructedExactSymbolBinding(json, nodes, local_table);
  if (symbol == nullptr && json.kind != JsonValue::Kind::Null)
    throw std::runtime_error(
        "AST JSON failed to restore one exact symbol binding");
  return symbol;
}

size_t exactSymbolBindingEntryIndex(const JsonValue &binding,
                                    const JsonValue &entries) {
  if (entries.kind != JsonValue::Kind::Array)
    throw std::runtime_error("AST JSON alias binding table is not an array");
  const auto name = binding.requiredName("binding_name");
  const auto &symbol = binding.at("symbol");
  const auto kind = symbol.requiredString("symbol_kind");
  std::optional<size_t> result;
  for (size_t index = 0; index < entries.array.size(); ++index) {
    const auto &candidate = entries.array[index];
    if (candidate.requiredName("entry_name") != name ||
        candidate.requiredString("symbol_kind") != kind ||
        !candidate.at("symbol").exactlyEquals(symbol))
      continue;
    if (result)
      throw std::runtime_error("AST JSON alias target binding is ambiguous");
    result = index;
  }
  if (!result)
    throw std::runtime_error(
        "AST JSON alias target has no exact recorded binding");
  return *result;
}

std::vector<size_t>
symbolDependencyOrder(const std::vector<std::optional<size_t>> &dependencies) {
  enum State { Unseen, Visiting, Complete };
  std::vector<State> states(dependencies.size(), Unseen);
  std::vector<size_t> order;
  order.reserve(dependencies.size());
  for (size_t index = 0; index < dependencies.size(); ++index) {
    std::vector<size_t> path;
    for (auto current = index;; current = *dependencies[current]) {
      if (states.at(current) == Complete)
        break;
      if (states[current] == Visiting)
        throw std::runtime_error("AST JSON alias targets contain a cycle");
      states[current] = Visiting;
      path.push_back(current);
      if (!dependencies[current])
        break;
    }
    for (auto position = path.rbegin(); position != path.rend(); ++position) {
      states[*position] = Complete;
      order.push_back(*position);
    }
  }
  return order;
}

std::function<SgSymbol *()> prepareSymbolForKindAndBasis(VariantT kind,
                                                         SgNode *basis) {
  switch (kind) {
  case V_SgVariableSymbol:
    return symbolWithBasis<SgVariableSymbol>(isSgInitializedName(basis));
  case V_SgTemplateVariableSymbol:
    return symbolWithBasis<SgTemplateVariableSymbol>(
        isSgInitializedName(basis));
  case V_SgEnumFieldSymbol:
    return symbolWithBasis<SgEnumFieldSymbol>(isSgInitializedName(basis));
  case V_SgFunctionSymbol:
    return symbolWithBasis<SgFunctionSymbol>(isSgFunctionDeclaration(basis));
  case V_SgMemberFunctionSymbol:
    return symbolWithBasis<SgMemberFunctionSymbol>(
        isSgFunctionDeclaration(basis));
  case V_SgTemplateFunctionSymbol:
    return symbolWithBasis<SgTemplateFunctionSymbol>(
        isSgFunctionDeclaration(basis));
  case V_SgTemplateMemberFunctionSymbol:
    return symbolWithBasis<SgTemplateMemberFunctionSymbol>(
        isSgFunctionDeclaration(basis));
  case V_SgClassSymbol:
    return symbolWithBasis<SgClassSymbol>(isSgClassDeclaration(basis));
  case V_SgTemplateClassSymbol:
    return symbolWithBasis<SgTemplateClassSymbol>(
        isSgTemplateClassDeclaration(basis));
  case V_SgEnumSymbol:
    return symbolWithBasis<SgEnumSymbol>(isSgEnumDeclaration(basis));
  case V_SgTypedefSymbol:
    return symbolWithBasis<SgTypedefSymbol>(isSgTypedefDeclaration(basis));
  case V_SgTemplateTypedefSymbol:
    if (auto *instantiation =
            isSgTemplateInstantiationTypedefDeclaration(basis))
      return symbolWithBasis<SgTemplateTypedefSymbol>(instantiation);
    return symbolWithBasis<SgTemplateTypedefSymbol>(
        isSgTemplateTypedefDeclaration(basis));
  case V_SgLabelSymbol: {
    auto *declaration = isSgLabelStatement(basis);
    if (declaration == nullptr)
      throw std::runtime_error(
          "AST JSON label basis kind disagrees with its node");
    return [declaration]() -> SgSymbol * {
      return new SgLabelSymbol(declaration);
    };
  }
  case V_SgNamespaceSymbol:
    if (auto *declaration = isSgNamespaceDeclarationStatement(basis)) {
      return [declaration]() -> SgSymbol * {
        return new SgNamespaceSymbol(declaration, nullptr);
      };
    }
    if (auto *alias = isSgNamespaceAliasDeclarationStatement(basis)) {
      return [alias] { return new SgNamespaceSymbol(nullptr, alias); };
    }
    throw std::runtime_error("AST JSON namespace symbol has invalid basis");
  case V_SgNonrealSymbol:
    return symbolWithBasis<SgNonrealSymbol>(isSgNonrealDecl(basis));
  case V_SgTemplateSymbol:
    return symbolWithBasis<SgTemplateSymbol>(isSgTemplateDeclaration(basis));
  default:
    throw std::runtime_error("AST JSON symbol kind cannot be constructed from "
                             "a declaration basis");
  }
}

SgSymbol *createSymbolForKindAndBasis(VariantT kind, SgNode *basis) {
  auto construct = prepareSymbolForKindAndBasis(kind, basis);
  return construct();
}

std::function<SgSymbol *()>
prepareExternalSymbolFromJson(const JsonValue &json, const NodeMap &nodes,
                              SgSymbolTable *owner_table) {
  const std::string kind = json.requiredString("symbol_kind");
  const VariantT symbol_variant = symbolVariantFromJsonKind(kind);
  const std::string name = json.requiredString("symbol_name");
  const JsonValue *external_function = json.find("external_function");
  const JsonValue *external_class = json.find("external_class");
  const int identity_count =
      (external_function != nullptr) + (external_class != nullptr);
  if (identity_count != 1) {
    throw std::runtime_error(
        "AST JSON external symbol requires exactly one declaration basis");
  }
  if (external_function != nullptr &&
      (!external_function->requiredBool("present") ||
       symbol_variant != V_SgFunctionSymbol)) {
    throw std::runtime_error(
        "AST JSON external function symbol has an incompatible basis");
  }
  if (external_class != nullptr) {
    if (!external_class->requiredBool("present") ||
        symbol_variant != V_SgClassSymbol) {
      throw std::runtime_error(
          "AST JSON external class symbol has an incompatible basis");
    }
  }
  const JsonValue *identity;
  if (external_function != nullptr)
    identity = external_function;
  else
    identity = external_class;
  if (identity->requiredString("name") != name)
    throw std::runtime_error(
        "AST JSON external symbol has a conflicting basis name");
  std::function<SgNode *()> construct_basis;
  if (external_function != nullptr) {
    construct_basis = decodeExternalFunction(*external_function, nodes);
  } else {
    construct_basis = decodeExternalClassDeclaration(*external_class);
  }
  return [construct_basis = std::move(construct_basis), symbol_variant, name,
          kind, owner_table]() -> SgSymbol * {
    SgNode *basis = construct_basis();
    if (SgFunctionDeclaration *function = isSgFunctionDeclaration(basis)) {
      SgFunctionDeclaration *canonical_declaration =
          isSgFunctionDeclaration(function->get_firstNondefiningDeclaration());
      SgScopeStatement *scope = canonical_declaration != nullptr
                                    ? canonical_declaration->get_scope()
                                    : nullptr;
      if (owner_table != nullptr) {
        if (scope == nullptr || scope->get_symbol_table() != owner_table ||
            canonical_declaration->get_firstNondefiningDeclaration() !=
                canonical_declaration)
          throw std::runtime_error("AST JSON external function symbol has a "
                                   "conflicting table owner");
        auto symbol = std::make_unique<SgFunctionSymbol>(canonical_declaration);
        if (symbolName(symbol.get()) != name)
          throw std::runtime_error(
              "AST JSON external function symbol has a conflicting name");
        return symbol.release();
      }
      SgSymbol *canonical_symbol =
          scope != nullptr
              ? scope->find_symbol_from_declaration(canonical_declaration)
              : nullptr;
      if (canonical_symbol == nullptr ||
          canonical_symbol->variantT() != V_SgFunctionSymbol ||
          symbolName(canonical_symbol) != name ||
          canonical_symbol->get_symbol_basis() != canonical_declaration ||
          canonical_symbol->get_parent() != scope->get_symbol_table() ||
          !scope->get_symbol_table()->exists(canonical_symbol)) {
        throw std::runtime_error(
            "AST JSON external function symbol has no exact canonical "
            "declaration-owned binding: " +
            kind);
      }
      return canonical_symbol;
    }
    std::unique_ptr<SgSymbol> symbol(
        prepareSymbolForKindAndBasis(symbol_variant, basis)());
    if (symbol == nullptr || symbol->get_symbol_basis() == nullptr ||
        symbolName(symbol.get()) != name) {
      throw std::runtime_error(
          "AST JSON cannot reconstruct external symbol reference: " + kind);
    }
    return symbol.release();
  };
}

SgSymbol *createExternalSymbolFromJson(const JsonValue &json,
                                       const NodeMap &nodes,
                                       SgSymbolTable *owner_table) {
  return prepareExternalSymbolFromJson(json, nodes, owner_table)();
}

void validateExternalSymbolBasisOwnership(SgSymbol *symbol) {
  if (symbol == nullptr) {
    throw std::runtime_error("AST JSON cannot validate a null external symbol");
  }
  SgNode *basis = symbol->get_symbol_basis();
  if (SgFunctionDeclaration *decl = isSgFunctionDeclaration(basis)) {
    SgAuxiliaryDeclarationList *auxiliary =
        isSgAuxiliaryDeclarationList(decl->get_parent());
    SgScopeStatement *scope = decl->get_scope();
    if (isAstJsonExternalFunction(decl)) {
      auto *canonical = scope != nullptr
                            ? scope->find_symbol_from_declaration(decl)
                            : nullptr;
      if (decl->get_parent() == nullptr ||
          decl->get_firstNondefiningDeclaration() != decl ||
          canonical == nullptr || canonical->get_symbol_basis() != decl ||
          canonical->variantT() != V_SgFunctionSymbol ||
          canonical->get_parent() != scope->get_symbol_table() ||
          !scope->get_symbol_table()->exists(canonical))
        throw std::runtime_error(
            "AST JSON external function has no exact canonical symbol owner");
      if (auxiliary != nullptr &&
          (auxiliary->get_parent() != scope ||
           scope->get_auxiliary_declarations() != auxiliary ||
           std::count(auxiliary->get_declarations().begin(),
                      auxiliary->get_declarations().end(), decl) != 1))
        throw std::runtime_error(
            "AST JSON external function has conflicting auxiliary ownership");
    }
  }
  if (SgClassDeclaration *decl = isSgClassDeclaration(basis)) {
    if (!isAstJsonExternalClassDeclaration(decl)) {
      return;
    }
    SgScopeStatement *scope = decl->get_scope();
    if (scope == nullptr || decl->get_parent() != scope) {
      throw std::runtime_error(
          "AST JSON external class shell does not belong to its isolated "
          "semantic scope");
    }
    SgGlobal *external_global = isSgGlobal(scope);
    if (external_global == nullptr ||
        external_global->get_parent() != nullptr) {
      throw std::runtime_error(
          "AST JSON external class shell has no isolated semantic root");
    }
  }
}

bool symbolTablePreferencesMatch(
    const std::vector<const ExpectedSymbolTablePreference *> &entries) {
  for (const ExpectedSymbolTablePreference *entry : entries) {
    ROSE_ASSERT(entry != nullptr);
    ROSE_ASSERT(entry->table != nullptr);
    ROSE_ASSERT(entry->symbol != nullptr);
    if (symbolIsLookupPreferred(entry->table, entry->entry_name,
                                entry->symbol) != entry->lookup_preferred) {
      return false;
    }
  }
  return true;
}

void removeSymbolTablePreferenceGroup(
    const std::vector<const ExpectedSymbolTablePreference *> &entries) {
  for (const ExpectedSymbolTablePreference *entry : entries) {
    ROSE_ASSERT(entry != nullptr);
    ROSE_ASSERT(entry->table != nullptr);
    ROSE_ASSERT(entry->symbol != nullptr);
    if (!entry->table->exists(entry->entry_name, entry->symbol)) {
      std::ostringstream message;
      message << "AST JSON cannot reorder missing symbol-table entry";
      message << " entry=" << entry->entry_name.getString();
      message << " symbol=" << entry->symbol->class_name();
      message << " symbol_name=" << entry->symbol->get_name().getString();
      throw std::runtime_error(message.str());
    }
    entry->table->remove(entry->symbol);
  }
}

void insertSymbolTablePreferenceGroup(
    const std::vector<const ExpectedSymbolTablePreference *> &entries) {
  for (const ExpectedSymbolTablePreference *entry : entries) {
    ROSE_ASSERT(entry != nullptr);
    ROSE_ASSERT(entry->table != nullptr);
    ROSE_ASSERT(entry->symbol != nullptr);
    entry->table->insert(entry->entry_name, entry->symbol);
  }
}

SymbolTablePreferenceGroups groupSymbolTablePreferences(
    const std::vector<ExpectedSymbolTablePreference> &entries) {
  SymbolTablePreferenceGroups groups;
  using NameGroups = std::unordered_map<SgName, size_t, hash_Name, eqstr>;
  std::map<std::pair<SgSymbolTable *, VariantT>, NameGroups> indexes;
  for (const ExpectedSymbolTablePreference &entry : entries) {
    const VariantT category = entry.category;
    if (category == V_SgSymbol) {
      if (entry.lookup_preferred)
        throw std::runtime_error(
            "AST JSON unsupported symbol lookup preference for " +
            entry.entry_name.getString());
      continue;
    }
    if (entry.table != nullptr)
      ROSE_ASSERT(entry.table->get_table() != nullptr);
    auto names = indexes.try_emplace(std::make_pair(entry.table, category));
    auto group =
        names.first->second.try_emplace(entry.entry_name, groups.size());
    if (group.second)
      groups.emplace_back();
    groups[group.first->second].push_back(&entry);
  }
  return groups;
}

void validateSymbolTablePreferenceGroups(
    const std::vector<ExpectedSymbolTablePreference> &entries) {
  for (const auto &group : groupSymbolTablePreferences(entries)) {
    const auto preferred_count =
        std::count_if(group.begin(), group.end(),
                      [](const ExpectedSymbolTablePreference *entry) {
                        return entry->lookup_preferred;
                      });
    if (preferred_count != 1)
      throw std::runtime_error("AST JSON symbol preference group " +
                               group.front()->entry_name.getString() + "/" +
                               std::to_string(group.front()->category) +
                               " does not identify one exact preferred entry");
  }
}

void enforceSymbolTablePreferences(
    const std::vector<ExpectedSymbolTablePreference> &entries) {
  for (const auto &group : groupSymbolTablePreferences(entries)) {
    if (group.size() < 2 || symbolTablePreferencesMatch(group)) {
      continue;
    }

    auto ordered = group;
    const auto preferred =
        std::stable_partition(ordered.begin(), ordered.end(),
                              [](const ExpectedSymbolTablePreference *entry) {
                                return !entry->lookup_preferred;
                              });
    const auto preferred_count = std::distance(preferred, ordered.end());
    if (preferred_count != 1) {
      std::ostringstream message;
      message << "AST JSON cannot enforce symbol lookup preference";
      message << " entry=" << group.front()->entry_name;
      message << " category="
              << symbolLookupPreferenceCategory(group.front()->symbol);
      message << " preferred_count=" << preferred_count;
      throw std::runtime_error(message.str());
    }

    removeSymbolTablePreferenceGroup(group);
    insertSymbolTablePreferenceGroup(ordered);
    if (symbolTablePreferencesMatch(group)) {
      continue;
    }

    std::ostringstream message;
    message << "AST JSON failed to enforce symbol lookup preference";
    message << " entry=" << group.front()->entry_name;
    message << " category="
            << symbolLookupPreferenceCategory(group.front()->symbol);
    throw std::runtime_error(message.str());
  }
}

void validateSymbolTablePreferences(
    const std::vector<ExpectedSymbolTablePreference> &entries) {
  for (const ExpectedSymbolTablePreference &entry : entries) {
    ROSE_ASSERT(entry.table != nullptr);
    ROSE_ASSERT(entry.symbol != nullptr);
    const bool actual =
        symbolIsLookupPreferred(entry.table, entry.entry_name, entry.symbol);
    if (actual != entry.lookup_preferred) {
      std::ostringstream message;
      message << "AST JSON failed to restore symbol lookup preference";
      message << " entry=" << entry.entry_name.getString();
      message << " symbol=" << entry.symbol->class_name();
      message << " symbol_name=" << entry.symbol->get_name().getString();
      message << " expected="
              << (entry.lookup_preferred ? "preferred" : "non-preferred");
      message << " actual=" << (actual ? "preferred" : "non-preferred");
      throw std::runtime_error(message.str());
    }
  }
}

SerializedSymbolTableEntry::SerializedSymbolTableEntry(SgSymbolTable *owner,
                                                       const JsonValue &entry)
    : SerializedSymbolTableEntry(entry) {
  ASSERT_not_null(owner);
  table = owner;
}

SerializedSymbolTableEntry::SerializedSymbolTableEntry(const JsonValue &entry)
    : symbol_kind(
          symbolVariantFromJsonKind(entry.requiredString("symbol_kind"))),
      lookup_preferred(entry.requiredBool("lookup_preferred")),
      basis_id(symbol_kind == V_SgAliasSymbol
                   ? std::nullopt
                   : std::optional<uint64_t>(
                         entry.at("symbol").requiredNonnegativeNodeId(
                             "symbol_declaration"))),
      entry_name(entry.requiredName("entry_name")) {
  if (const JsonValue *symbol = entry.find("symbol")) {
    if (symbolVariantFromJsonKind(symbol->requiredString("symbol_kind")) !=
        symbol_kind)
      throw std::runtime_error(
          "AST JSON symbol table entry kind disagrees with its symbol");
  }
  if (symbol_kind == V_SgAliasSymbol) {
    const JsonValue &causes = entry.at("alias_causal_nodes");
    if (causes.kind != JsonValue::Kind::Array || causes.array.empty())
      throw std::runtime_error(
          "AST JSON alias_causal_nodes field is not a non-empty array");
    for (const JsonValue &cause : causes.array) {
      const int64_t id = cause.asInt();
      if (id <= 0)
        throw std::runtime_error("AST JSON " +
                                 entry.requiredString("symbol_kind") +
                                 " has an invalid causal node ID");
      causal_ids.push_back(static_cast<uint64_t>(id));
    }
    visibility.emplace(entry);
  }
}

VisibilitySymbolFields::VisibilitySymbolFields(const JsonValue &entry,
                                               SgSymbolTable *receiver_table)
    : kind(symbolVariantFromJsonKind(entry.requiredString("symbol_kind"))),
      target_binding(entry.find("alias_target_binding")),
      target(target_binding != nullptr ? &target_binding->at("symbol")
                                       : &entry.at("alias_target")),
      target_kind(
          symbolVariantFromJsonKind(target->requiredString("symbol_kind"))),
      basis_id(target->requiredNonnegativeNodeId("symbol_declaration")),
      new_name(entry.requiredName("alias_new_name")),
      is_renamed(entry.requiredBool("alias_is_renamed")),
      local_table(receiver_table) {
  ROSE_ASSERT(kind == V_SgAliasSymbol);
  const bool visibility_target = target_kind == V_SgAliasSymbol;
  if (visibility_target != (target_binding != nullptr) ||
      (target_binding != nullptr && entry.find("alias_target") != nullptr))
    throw std::runtime_error(
        "AST JSON alias target requires one exact binding representation");
  if (target_binding != nullptr) {
    if (const auto *local = target_binding->find("binding_local")) {
      if (!local->asBool() || local_table == nullptr ||
          target_binding->find("binding_scope") != nullptr)
        throw std::runtime_error(
            "AST JSON alias local binding has no exact receiver");
    } else
      requiredPositiveId(target_binding->at("binding_scope"),
                         "alias target scope");
    if (target_binding->requiredName("binding_name").is_null())
      throw std::runtime_error(
          "AST JSON alias target has an empty binding name");
  }
  const std::string name = target->requiredString("symbol_name");
  const JsonValue &serializedSymbol = entry.at("symbol");
  if (basis_id !=
      serializedSymbol.requiredNonnegativeNodeId("symbol_declaration")) {
    throw std::runtime_error("AST JSON " + std::string(getVariantName(kind)) +
                             " basis diverges from its original symbol");
  }
}

static SgSymbol *visibilitySymbolTarget(const VisibilitySymbolFields &fields,
                                        const NodeMap &nodes) {
  SgSymbol *target;
  if (fields.target_binding != nullptr) {
    target = exactBoundSymbolFromJson(*fields.target_binding, nodes,
                                      fields.local_table);
  } else if (fields.basis_id == 0) {
    ROSE_ASSERT(fields.construct_external_target);
    target = fields.construct_external_target();
  } else {
    target = symbolFromJson(*fields.target, nodes);
  }
  if (target == nullptr || target->get_symbol_basis() == nullptr)
    throw std::runtime_error("AST JSON visibility symbol has no exact target");
  validateExternalSymbolBasisOwnership(target);
  return target;
}

static std::unique_ptr<SgSymbol>
constructVisibilitySymbol(const VisibilitySymbolFields &fields,
                          SgSymbol *target, SgNodePtrList causes) {
  ROSE_ASSERT(fields.kind == V_SgAliasSymbol);
  auto alias = std::make_unique<SgAliasSymbol>(target, fields.is_renamed,
                                               fields.new_name);
  alias->get_causal_nodes().swap(causes);
  return alias;
}

std::unique_ptr<SgSymbol>
constructVisibilitySymbol(const VisibilitySymbolFields &fields,
                          const NodeMap &nodes, SgNodePtrList causes) {
  return constructVisibilitySymbol(
      fields, visibilitySymbolTarget(fields, nodes), std::move(causes));
}

static SgSymbol *
existingOrdinarySymbolTableEntry(const SerializedSymbolTableEntry &record,
                                 SgNode *basis) {
  SgSymbolTable *table = record.table;
  const SgName &entry_name = record.entry_name;
  const VariantT expected_variant = record.symbol_kind;
  SgSymbol *symbol = nullptr;
  for (SgSymbol *candidate : table->find_symbols_with_exact_basis(basis)) {
    if (candidate->variantT() == expected_variant &&
        table->stored_name_of(candidate) == entry_name) {
      if (symbol != nullptr) {
        throw std::runtime_error(
            "AST JSON scope symbol table holds duplicate entries for " +
            entry_name.getString());
      }
      symbol = candidate;
    }
  }
  if (expected_variant == V_SgNamespaceSymbol)
    validateNamespaceSymbolKey(entry_name, basis);
  if (symbol != nullptr)
    validateExternalSymbolBasisOwnership(symbol);
  return symbol;
}

std::function<SgSymbol *()>
SerializedSymbolTableEntry::prepare(const NodeMap &nodes) const {
  return prepareSymbolForKindAndBasis(symbol_kind,
                                      nodeById(nodes, basis_id.value()));
}

static SgSymbol *
constructOrdinarySymbolTableEntry(const SerializedSymbolTableEntry &record,
                                  const NodeMap &nodes) {
  SgSymbolTable *table = record.table;
  const SgName &entry_name = record.entry_name;
  const VariantT expected_variant = record.symbol_kind;
  SgNode *basis = nodeById(nodes, record.basis_id.value());
  SgSymbol *symbol = existingOrdinarySymbolTableEntry(record, basis);
  std::unique_ptr<SgSymbol> owned_symbol;
  if (symbol == nullptr) {
    auto construct = record.construct;
    if (!construct)
      construct = record.prepare(nodes);
    owned_symbol.reset(construct());
    symbol = owned_symbol.get();
  }
  if (symbol == nullptr || symbol->get_symbol_basis() == nullptr) {
    std::ostringstream message;
    message << "AST JSON cannot reconstruct symbol table entry"
            << " kind=" << getVariantName(expected_variant)
            << " basis=" << basis->sage_class_name();
    throw std::runtime_error(message.str());
  }
  if (owned_symbol != nullptr) {
    validateExternalSymbolBasisOwnership(symbol);
    table->insert(entry_name, symbol);
    owned_symbol.release();
  }
  return symbol;
}

static bool
deferredSymbolDependenciesReady(const SerializedSymbolTableEntry &record,
                                const NodeMap &nodes) {
  if (!record.visibility) {
    const uint64_t basis_id = record.basis_id.value();
    if (basis_id == 0)
      throw std::runtime_error(
          "AST JSON pending ordinary symbol has no declaration basis");
    return nodes.count(basis_id) != 0;
  }
  bool ready = true;
  for (uint64_t id : record.causal_ids) {
    if (nodes.count(id) == 0)
      ready = false;
  }
  if (record.visibility->target_binding != nullptr)
    return ready && exactSymbolBindingDependenciesReady(
                        *record.visibility->target_binding, nodes);
  const uint64_t basis_id = record.visibility->basis_id;
  if (basis_id == 0)
    return ready;
  const auto basis = nodes.find(basis_id);
  if (basis == nodes.end())
    return false;
  SgScopeStatement *scope = nullptr;
  if (auto *name = isSgInitializedName(basis->second))
    scope = name->get_scope();
  else if (auto *declaration = isSgDeclarationStatement(basis->second))
    scope = declaration->get_scope();
  else if (record.visibility->target_kind == V_SgLabelSymbol)
    scope = labelSymbolScopeForBasis(basis->second);
  if (!ready || scope == nullptr)
    return false;
  ROSE_ASSERT(scope->get_symbol_table() != nullptr);
  return !scope->get_symbol_table()
              ->find_symbols_with_exact_basis(basis->second)
              .empty();
}

bool constructPendingSerializedSymbols(
    SerializedSymbolTableConstruction &construction, const NodeMap &nodes,
    bool require_complete) {
  bool constructed = false;
  bool progress;
  do {
    progress = false;
    for (size_t index = 0; index < construction.pending.size();) {
      const auto &entry = construction.pending[index];
      ROSE_ASSERT(entry.table != nullptr);
      if (!deferredSymbolDependenciesReady(entry, nodes)) {
        ++index;
        continue;
      }
      SgSymbol *symbol = nullptr;
      if (entry.visibility) {
        SgNodePtrList causes;
        for (uint64_t id : entry.causal_ids)
          causes.push_back(nodeById(nodes, id));
        const auto &fields = *entry.visibility;
        auto *target = visibilitySymbolTarget(fields, nodes);
        symbol =
            existingOrdinarySymbolTableEntry(entry, target->get_symbol_basis());
        if (symbol != nullptr) {
          auto *alias = isSgAliasSymbol(symbol);
          const bool matches = alias != nullptr &&
                               alias->get_alias() == target &&
                               alias->get_isRenamed() == fields.is_renamed &&
                               alias->get_new_name() == fields.new_name &&
                               alias->get_causal_nodes() == causes;
          if (!matches)
            throw std::runtime_error("AST JSON visibility symbol differs from "
                                     "its existing exact binding");
        } else {
          auto owned_symbol =
              constructVisibilitySymbol(fields, target, std::move(causes));
          entry.table->insert(entry.entry_name, owned_symbol.get());
          symbol = owned_symbol.release();
        }
      } else {
        symbol = constructOrdinarySymbolTableEntry(entry, nodes);
      }
      construction.preferences.push_back(
          {entry.table, entry.entry_name, symbol, entry.lookup_preferred});
      construction.preferences_finalized = false;
      construction.pending.erase(construction.pending.begin() + index);
      progress = constructed = true;
    }
  } while (progress);
  if (require_complete && !construction.pending.empty())
    throw std::runtime_error("AST JSON symbol entries have missing or cyclic "
                             "construction dependencies");
  if (construction.pending.empty() && !construction.preferences_finalized) {
    enforceSymbolTablePreferences(construction.preferences);
    validateSymbolTablePreferences(construction.preferences);
    construction.preferences_finalized = true;
  }
  return constructed;
}

std::vector<SerializedSymbolTableEntry>
symbolTableEntriesFromRecord(const NodeRecord &record) {
  static const VariantVector scopes(V_SgScopeStatement);
  if (!kindInVariants(record.kind, scopes))
    throw std::runtime_error("AST JSON symbol table owner is not a scope: " +
                             record.kind);
  const JsonValue &entries = record.properties.at("symbol_table");
  if (entries.kind != JsonValue::Kind::Array)
    throw std::runtime_error(
        "AST JSON symbol_table field is not an array for " + record.kind);
  std::vector<SerializedSymbolTableEntry> decoded;
  decoded.reserve(entries.array.size());
  for (const JsonValue &entry : entries.array)
    decoded.emplace_back(entry);
  std::vector<ExpectedSymbolTablePreference> preferences;
  preferences.reserve(decoded.size());
  for (const auto &entry : decoded)
    preferences.emplace_back(nullptr, entry.entry_name, entry.symbol_kind,
                             entry.lookup_preferred);
  validateSymbolTablePreferenceGroups(preferences);
  return decoded;
}

void restoreSerializedSymbolTables(
    const AstFileRecord &ast, const NodeMap &nodes,
    const std::unordered_set<uint64_t> &scope_ids,
    SerializedSymbolTableConstruction *construction) {
  SerializedSymbolTableRecords records;
  for (const NodeRecord &record : ast.nodes)
    if (scope_ids.count(record.id) != 0)
      records.emplace(record.id, symbolTableEntriesFromRecord(record));
  restoreSerializedSymbolTables(ast, nodes, scope_ids, records, construction);
}

void restoreSerializedSymbolTables(
    const AstFileRecord &ast, const NodeMap &nodes,
    const std::unordered_set<uint64_t> &scope_ids,
    const SerializedSymbolTableRecords &records,
    SerializedSymbolTableConstruction *construction) {
  SerializedSymbolTableConstruction local_construction;
  auto &state = construction != nullptr ? *construction : local_construction;
  auto &deferred_entries = state.pending;
  auto &expected_preferences = state.preferences;
  state.preferences_finalized = false;
  struct ScopeSymbols {
    SgSymbolTable *table;
    std::vector<SerializedSymbolTableEntry> entries;
  };
  std::vector<ScopeSymbols> prepared_scopes;

  for (const NodeRecord &record : ast.nodes) {
    if (scope_ids.count(record.id) == 0)
      continue;
    auto restored_node = nodes.find(record.id);
    if (restored_node == nodes.end()) {
      throw std::runtime_error("AST JSON scope was not built before its "
                               "symbol-table reconstruction: " +
                               record.kind);
    }
    SgScopeStatement *scope = isSgScopeStatement(restored_node->second);
    if (scope == nullptr) {
      throw std::runtime_error("AST JSON symbol table owner is not a scope: " +
                               record.kind);
    }

    SgSymbolTable *table = scope->get_symbol_table();
    ROSE_ASSERT(table != nullptr && table->get_parent() == scope);
    auto decoded_entries = records.at(record.id);
    for (std::size_t index = 0; index < decoded_entries.size(); ++index) {
      auto &decoded = decoded_entries[index];
      ROSE_ASSERT(decoded.table == nullptr);
      decoded.table = table;
      if (decoded.visibility) {
        for (uint64_t id : decoded.causal_ids)
          if (nodes.count(id) == 0)
            ast.node(id);
        const uint64_t target_id = decoded.visibility->basis_id;
        if (decoded.visibility->target_binding != nullptr) {
          ast.node(
              decoded.visibility->target_binding->requiredNonnegativeNodeId(
                  "binding_scope"));
        } else if (target_id == 0)
          decoded.visibility->construct_external_target =
              prepareExternalSymbolFromJson(*decoded.visibility->target, nodes,
                                            nullptr);
        else if (nodes.count(target_id) == 0)
          ast.node(target_id);
        continue;
      }
      if (*decoded.basis_id == 0) {
        decoded.construct = prepareExternalSymbolFromJson(
            record.properties.at("symbol_table").array.at(index).at("symbol"),
            nodes, table);
        continue;
      }
      auto basis = nodes.find(*decoded.basis_id);
      if (basis == nodes.end()) {
        const NodeRecord &basis_record = ast.node(*decoded.basis_id);
        if (basis_record.kind != "SgInitializedName" &&
            basis_record.kind != "SgEnumDeclaration" &&
            basis_record.kind != "SgNamespaceAliasDeclarationStatement" &&
            basis_record.kind != "SgTypedefDeclaration" &&
            basis_record.kind != "SgTemplateTypedefDeclaration" &&
            basis_record.kind != "SgNonrealDecl" &&
            basis_record.kind != "SgTemplateInstantiationTypedefDeclaration" &&
            !(decoded.symbol_kind == V_SgLabelSymbol &&
              requiresDelayedRebuild(basis_record))) {
          throw std::runtime_error(
              "AST JSON symbol table entry references unbuilt node " +
              std::to_string(*decoded.basis_id));
        }
        continue;
      }
      decoded.construct = decoded.prepare(nodes);
      existingOrdinarySymbolTableEntry(decoded, basis->second);
    }
    prepared_scopes.push_back({table, std::move(decoded_entries)});
  }
  for (const ScopeSymbols &prepared : prepared_scopes) {
    SgSymbolTable *table = prepared.table;
    const auto &decoded_entries = prepared.entries;
    for (SgNode *existing_node : table->get_symbols()) {
      SgSymbol *existing = isSgSymbol(existing_node);
      if (existing == nullptr) {
        throw std::runtime_error(
            "AST JSON scope symbol table holds a non-symbol entry for " +
            table->get_parent()->class_name());
      }
      bool described = false;
      for (const auto &candidate : decoded_entries) {
        if (candidate.entry_name != table->stored_name_of(existing) ||
            candidate.symbol_kind != existing->variantT()) {
          continue;
        }
        const uint64_t basis_id = candidate.basis_id
                                      ? *candidate.basis_id
                                      : candidate.visibility->basis_id;
        const auto basis = nodes.find(basis_id);
        const bool basis_matches =
            basis_id > 0 && basis != nodes.end() &&
            basis->second == existing->get_symbol_basis();
        if (basis_matches) {
          described = true;
          break;
        }
      }
      if (!described) {
        throw std::runtime_error(
            "AST JSON scope symbol table holds an entry not described by "
            "its serialized entries for " +
            table->get_parent()->class_name());
      }
    }
  }
  for (const ScopeSymbols &prepared : prepared_scopes) {
    SgSymbolTable *table = prepared.table;
    for (const auto &decoded : prepared.entries) {
      const SgName &entry_name = decoded.entry_name;
      const bool lookup_preferred = decoded.lookup_preferred;
      if (decoded.visibility) {
        deferred_entries.push_back(decoded);
        continue;
      }

      const uint64_t basis_id = decoded.basis_id.value();
      if (basis_id == 0) {
        SgSymbol *raw_symbol = decoded.construct();
        if (raw_symbol != nullptr && raw_symbol->get_parent() != nullptr) {
          throw std::runtime_error(
              "AST JSON external symbol table entry is already owned");
        }
        std::unique_ptr<SgSymbol> symbol(raw_symbol);
        if (symbol == nullptr || symbol->get_symbol_basis() == nullptr) {
          throw std::runtime_error(
              "AST JSON failed to reconstruct external symbol table entry");
        }
        table->insert(entry_name, symbol.get());
        SgSymbol *published = symbol.release();
        validateExternalSymbolBasisOwnership(published);
        expected_preferences.push_back(
            {table, entry_name, published, lookup_preferred});
        continue;
      }
      if (nodes.count(basis_id) == 0) {
        deferred_entries.push_back(decoded);
        continue;
      }
      SgSymbol *symbol = constructOrdinarySymbolTableEntry(decoded, nodes);
      expected_preferences.push_back(
          {table, entry_name, symbol, lookup_preferred});
    }
  }

  constructPendingSerializedSymbols(state, nodes, construction == nullptr);
}

SgClassSymbol *classSymbolForDeclaration(SgClassDeclaration *decl) {
  SgScopeStatement *scope = decl != nullptr ? decl->get_scope() : nullptr;
  SgClassSymbol *symbol =
      scope != nullptr
          ? isSgClassSymbol(scope->find_symbol_from_declaration(decl))
          : nullptr;
  if (symbol == nullptr || symbol->get_declaration() != decl) {
    throw std::runtime_error(
        "AST JSON class symbol reference has no exact restored "
        "symbol-table binding");
  }
  return symbol;
}

SgNonrealSymbol *nonrealSymbolForDeclaration(SgNonrealDecl *decl) {
  SgScopeStatement *scope = decl != nullptr ? decl->get_scope() : nullptr;
  SgNonrealSymbol *symbol =
      scope != nullptr
          ? isSgNonrealSymbol(scope->find_symbol_from_declaration(decl))
          : nullptr;
  if (symbol == nullptr || symbol->get_declaration() != decl) {
    throw std::runtime_error(
        "AST JSON nonreal symbol reference has no exact restored "
        "symbol-table binding");
  }
  return symbol;
}

SgTemplateArgumentPtrList templateArgumentListFromJson(const JsonValue &json,
                                                       const NodeMap &nodes,
                                                       SgNode *parent) {
  SgTemplateArgumentPtrList result;
  if (json.kind != JsonValue::Kind::Array) {
    throw std::runtime_error("AST JSON template argument list is not an array");
  }
  if (parent == nullptr) {
    throw std::runtime_error("AST JSON template argument list has no owner");
  }
  std::unordered_set<SgTemplateArgument *> seen;
  for (const JsonValue &arg_json : json.array) {
    const int64_t raw_id = arg_json.asInt();
    if (raw_id <= 0) {
      throw std::runtime_error(
          "AST JSON template argument ID must be positive");
    }
    const uint64_t id = static_cast<uint64_t>(raw_id);
    SgTemplateArgument *argument = nodeByIdAs<SgTemplateArgument>(nodes, id);
    if (!seen.insert(argument).second) {
      throw std::runtime_error(
          "AST JSON template argument list repeats a node");
    }
    if (argument->get_parent() != nullptr && argument->get_parent() != parent) {
      throw std::runtime_error(
          "AST JSON template argument has a different owner");
    }
    result.push_back(argument);
  }
  for (SgTemplateArgument *argument : result)
    argument->set_parent(parent);
  return result;
}

} // namespace AstJson
} // namespace Rose
