#ifndef REX_DIRECTIVE_NAMES_H
#define REX_DIRECTIVE_NAMES_H

#include "Cxx_Grammar.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

// Finds what the names in the clauses of a directive mean. No C++ compiler
// sees a directive, so this follows the rules of C and C++ in the symbol
// tables of the program.
class DirectiveNames {
public:
  // A part of a qualified name
  struct Component {
    std::string name;
    // Null if no "<" follows the name. The arguments belong to the caller.
    const SgTemplateArgumentPtrList *template_arguments = nullptr;
    // Whether "template" stands in front of the name
    bool has_template_keyword = false;
  };

  // A declarative directive describes a function, whose class and template
  // parameters it can name.
  explicit DirectiveNames(SgNode *directive,
                          SgFunctionDeclaration *described = nullptr);

  // The same names, and those of the variables that a clause or the directive
  // itself declares in the scope, which can be null
  DirectiveNames within(SgDeclarationScope *scope) const;

  // The value of a name whose components stand between "::". The first one
  // belongs to the global namespace if `global` is set.
  SgExpression *buildValue(const std::vector<Component> &components,
                           bool global) const;

  // The type that the name means, or null if it means something else. The name
  // of a tag stands behind "struct", "class", "union" or "enum".
  SgType *findType(const std::vector<Component> &components, bool global,
                   bool is_tag) const;

  // A reference to a member of the class
  SgExpression *buildMember(SgClassDefinition *definition,
                            const std::string &name) const;

  // A name whose meaning only an instance of a template tells
  SgExpression *buildDependentName(const std::vector<Component> &components,
                                   bool global) const;
  // The same for a name behind "typename"
  SgNonrealType *buildDependentType(const std::vector<Component> &components,
                                    bool global) const;

  // The type of an object. Inside of a class template its own objects have a
  // name such as "Box<T>" as their type. They get the type of the class, which
  // has the members.
  SgType *objectType(SgType *type) const;

  // Whether only an instance of a template tells which member of the object the
  // name means. A specialization can replace the class of an object.
  bool isDependentMember(SgType *object, const std::string &name) const;

  // What "this" points to
  struct Object {
    SgSymbol *class_symbol;
    SgType *type;
  };
  // Nothing outside of the member functions that have an object
  std::optional<Object> object() const;
  SgExpression *buildThis() const;

  using Functions = std::vector<SgFunctionSymbol *>;
  // The functions that the name can mean in a call with arguments of these
  // types: those that are visible here, and without a "::" also those in the
  // namespaces of the types. There is none if it means something else, such as
  // a variable.
  struct CalledFunctions {
    Functions functions;
    // The block that declares them, without "using", or null
    SgScopeStatement *block = nullptr;
  };
  CalledFunctions calledFunctions(const std::vector<Component> &components,
                                  bool global,
                                  const std::vector<SgType *> &arguments) const;
  // Whether a call can leave out the argument for the parameter. Each visible
  // declaration can add defaults, but those of a block have their own ones.
  bool hasDefaultArgument(SgFunctionDeclaration *declared, size_t parameter,
                          SgScopeStatement *block) const;
  // The same for a parameter of a function template
  bool hasDefaultTemplateArgument(SgFunctionDeclaration *declared,
                                  size_t parameter) const;
  // The default type of the template parameter, or null
  SgType *defaultTemplateType(SgFunctionDeclaration *declared,
                              size_t parameter) const;
  // Whether only an instance of a template tells which function such a call
  // means
  bool isDependentCall(const std::vector<Component> &components, bool global,
                       const std::vector<SgType *> &arguments) const;
  // The member functions with the name, also without a "::". There is none if
  // the member is a variable.
  Functions memberFunctions(SgClassDefinition *definition,
                            const std::string &name) const;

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
    free_function,
    // What can stand behind "struct", "class", "union" or "enum"
    tag,
    value_or_type
  };
  struct Member {
    SgSymbol *symbol;
    SgClassDefinition *definition;
    SgClassDefinition *virtual_base;
  };
  // A name can also belong to a parameter of a template around the directive.
  struct Found {
    Symbols symbols;
    SgTemplateParameter *parameter = nullptr;
    int parameter_position = 0;
    // The block that declares a function with the name, without "using"
    SgScopeStatement *block = nullptr;
    // Whether only an instance of a template tells the meaning: an instance of
    // one around the directive, or one that the program uses only in
    // directives, which the tree doesn't have. The symbols are what the
    // templates have under this name, if p3c can know that.
    bool is_dependent = false;
  };

  // The function around the directive, or the one that it describes
  SgFunctionDeclaration *function() const;
  bool precedesDirective(SgNode *declaration) const;
  bool isVisible(SgSymbol *symbol, SgScopeStatement *scope) const;
  bool isHiddenFriend(SgSymbol *symbol) const;
  // The functions with the name that a block declares. Their symbols are in the
  // namespace around it.
  std::vector<SgFunctionDeclaration *>
  functionsOfBlock(SgScopeStatement *scope, const std::string &name) const;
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
  Found namesAtDirective(const std::string &name, Kind kind) const;
  Found find(const std::vector<Component> &components, bool global,
             Kind kind) const;
  // The functions that C++ finds because of the arguments' types
  Symbols functionsOfArguments(const std::string &name,
                               const std::vector<SgType *> &arguments) const;
  // Whether a visible declaration of the function has the property. The block
  // is the one that declares the function, or null.
  bool isGivenByDeclaration(
      SgFunctionDeclaration *declared, SgScopeStatement *block,
      const std::function<bool(SgFunctionDeclaration *)> &isGivenBy) const;

  SgNode *const directive_;
  SgFunctionDeclaration *const described_;
  // The innermost one is the last.
  std::vector<SgDeclarationScope *> scopes_of_clauses_;
  // The number of the token behind the directive, 0 if it isn't written in the
  // source
  const unsigned source_order_;
};

// The statements of the scope and the declarations that it owns without a
// place, such as those from included headers
std::vector<SgStatement *> statementsOf(SgScopeStatement *scope);

bool isSameArgument(SgTemplateArgument *first, SgTemplateArgument *second);

// The template that a partial specialization belongs to, or the template itself
SgTemplateClassDeclaration *
primaryTemplate(SgTemplateClassDeclaration *class_template);

// The instances of the class template that Sage knows, because the program uses
// them

std::vector<SgClassSymbol *>
instancesOf(SgTemplateClassDeclaration *class_template);

// A reference to a function, which can be a template or a member of a class.
// The qualified name of a virtual function means exactly this function.
SgExpression *buildFunctionReference(SgFunctionSymbol *symbol,
                                     bool is_qualified = false);

#endif
