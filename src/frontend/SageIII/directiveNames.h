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
  // A declarative directive describes a function, whose class and template
  // parameters it can name.
  explicit DirectiveNames(SgNode *directive,
                          SgFunctionDeclaration *described = nullptr);

  // The value of a name whose components stand between "::". The first one
  // belongs to the global namespace if `global` is set.
  SgExpression *buildValue(const std::vector<std::string> &components,
                           bool global) const;

  // A reference to a member of the class
  SgExpression *buildMember(SgClassDefinition *definition,
                            const std::string &name) const;

  SgExpression *buildThis() const;

  struct OperatorFunction {
    SgFunctionSymbol *symbol;
    // The class that has it as a member, which can be the one of a using
    // declaration, or null
    SgClassDefinition *definition;
  };
  // The functions with the name of an operator that its operands of these types
  // can select: the members of the first one's class, and the functions that
  // are visible here or belong to the namespaces of the types
  std::vector<OperatorFunction>
  operatorFunctions(const std::string &name,
                    const std::vector<SgType *> &operands) const;

  // Whether C++20 calls the function "operator==" for "!=" and for swapped
  // operands, too. A program that also has an "operator!=" with the same
  // parameters was written for the older rules. The operand is the first one.
  bool isRewriteTarget(const OperatorFunction &equality, SgType *operand) const;

  SgNode *directive() const { return directive_; }

private:
  using Symbols = std::vector<SgSymbol *>;
  using Namespaces = std::vector<SgNamespaceDefinitionStatement *>;
  enum class Kind {
    value,
    // What can stand before "::"
    qualifier,
    // A function that isn't a member of a class
    free_function
  };
  struct Member {
    SgSymbol *symbol;
    SgClassDefinition *definition;
    SgClassDefinition *virtual_base;
  };

  bool precedesDirective(SgNode *declaration) const;
  bool isVisible(SgSymbol *symbol, SgScopeStatement *scope) const;
  bool isHiddenFriend(SgSymbol *symbol) const;
  Symbols namesInScope(SgScopeStatement *scope, const std::string &name,
                       Kind kind) const;
  void addNamesInClass(SgClassDefinition *definition,
                       SgClassDefinition *virtual_base, const std::string &name,
                       Kind kind, std::vector<Member> &result) const;
  std::vector<Member> membersOfClass(SgClassDefinition *definition,
                                     const std::string &name, Kind kind) const;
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
  SgFunctionDeclaration *const described_;
  // The number of the token behind the directive, 0 if it isn't written in the
  // source
  const unsigned source_order_;
};

// The statements of the scope and the declarations that it owns without a
// place, such as those from included headers
std::vector<SgStatement *> statementsOf(SgScopeStatement *scope);

#endif
