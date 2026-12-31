#ifndef DIRECTIVE_EXPRESSIONS_H
#define DIRECTIVE_EXPRESSIONS_H

#include "directiveExpressionTypes.h"
#include "directiveNames.h"
#include "directiveOperators.h"

// The node of an operator with two operands that isn't a call
SgExpression *buildBuiltInOperation(DirectiveOperators::Surface operation,
                                    SgExpression *lhs, SgExpression *rhs,
                                    SgType *type);

// Builds the expressions in a directive.
class DirectiveExpressions {
public:
  using Operator = DirectiveOperators::Surface;

  struct Integer {
    unsigned long long value;
    // A literal that isn't decimal can have an unsigned type without a suffix.
    bool is_decimal;
    bool has_unsigned_suffix;
    // The number of "l" in the suffix
    unsigned longs;
  };

  // See DirectiveNames for the described function.
  explicit DirectiveExpressions(SgNode *directive,
                                SgFunctionDeclaration *described = nullptr)
      : DirectiveExpressions(directive, DirectiveNames(directive, described)) {}

  // See DirectiveNames::within.
  DirectiveExpressions within(SgDeclarationScope *scope) const {
    return DirectiveExpressions(directive_, names.within(scope));
  }

  // Operators of classes and enumerations are calls of their functions.
  SgExpression *buildUnary(Operator operation, SgExpression *operand) const;
  // A qualified name can be a member that doesn't belong to an object.
  SgExpression *buildAddress(SgExpression *operand,
                             bool is_qualified_name) const;
  // Assignments, subscripts and the comma, too
  SgExpression *buildBinary(Operator operation, SgExpression *lhs,
                            SgExpression *rhs) const;
  SgExpression *buildConditional(SgExpression *condition,
                                 SgExpression *true_expression,
                                 SgExpression *false_expression) const;
  // In a call, the arguments choose among the functions with the name.
  SgExpression *buildMember(SgExpression *base, const std::string &name,
                            bool through_pointer,
                            const SgExprListExp *arguments = nullptr) const;
  // The name of what is called with the arguments, see DirectiveNames
  SgExpression *buildCallee(const std::vector<DirectiveNames::Component> &name,
                            bool global, const SgExprListExp &arguments) const;
  // A call of a function or of an object with an operator()
  SgExpression *buildCall(SgExpression *callee, SgExprListExp *arguments) const;
  SgExpression *buildInteger(const Integer &integer,
                             const std::string &spelling) const;
  // base[lower : length : stride], where null stands for a missing bound
  SgExpression *buildSection(SgExpression *base, SgExpression *lower,
                             SgExpression *length, SgExpression *stride) const;

  const DirectiveNames names;
  const DirectiveExpressionTypes types;

private:
  DirectiveExpressions(SgNode *directive, const DirectiveNames &names)
      : names(names), types(directive), operators_(names),
        directive_(directive) {}

  const DirectiveOperators operators_;
  SgNode *directive_;
};

#endif
