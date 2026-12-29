#ifndef REX_DIRECTIVE_NAMES_H
#define REX_DIRECTIVE_NAMES_H

#include "Cxx_Grammar.h"

#include <optional>
#include <string>
#include <vector>

// Finds what the names in the clauses of a directive mean. No C++ compiler
// sees a directive, so this follows the rules of C and C++ in the symbol
// tables of the program.
class DirectiveNames {
public:
  explicit DirectiveNames(SgNode *directive);

  // The value of a name whose components stand between "::". The first one
  // belongs to the global namespace if `global` is set.
  SgExpression *buildValue(const std::vector<std::string> &components,
                           bool global) const;

  // A reference to a member of the class
  SgExpression *buildMember(SgClassDefinition *definition,
                            const std::string &name) const;

  SgExpression *buildThis() const;

private:
  using Symbols = std::vector<SgSymbol *>;
  using Namespaces = std::vector<SgNamespaceDefinitionStatement *>;
  enum class Kind { value, qualifier };
  struct Member {
    SgSymbol *symbol;
    SgClassDefinition *definition;
    SgClassDefinition *virtual_base;
  };

  bool precedesDirective(SgNode *declaration) const;
  bool isVisible(SgSymbol *symbol, SgScopeStatement *scope) const;
  Symbols namesInScope(SgScopeStatement *scope, const std::string &name,
                       Kind kind) const;
  void addNamesInClass(SgClassDefinition *definition,
                       SgClassDefinition *virtual_base, const std::string &name,
                       Kind kind, std::vector<Member> &result) const;
  Symbols namesInClass(SgClassDefinition *definition, const std::string &name,
                       Kind kind) const;
  Symbols namesInNamespace(SgScopeStatement *scope, const std::string &name,
                           Kind kind, Namespaces &visited) const;
  Symbols namesInQualifier(SgNode *qualifier, const std::string &name,
                           Kind kind) const;
  Namespaces nominatedNamespaces(SgScopeStatement *scope) const;
  Symbols namesAtDirective(const std::string &name, Kind kind,
                           SgExpression *&template_parameter) const;

  SgNode *const directive_;
  // The number of the token behind the directive, 0 if it isn't written in the
  // source
  const unsigned source_order_;
};

#endif
