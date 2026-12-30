#ifndef REX_DIRECTIVE_OPERATORS_H
#define REX_DIRECTIVE_OPERATORS_H

#include "directiveNames.h"

// Builds the calls of the functions that operators in the clauses of a
// directive stand for.
class DirectiveOperators {
public:
  using Surface = SgFunctionCallExp::source_operator_surface_enum;

  explicit DirectiveOperators(const DirectiveNames &names) : names_(names) {}

  // Null if the operator has its built-in meaning. A postfix operator has one
  // operand, too.
  SgExpression *build(Surface surface, SgExpression *left,
                      SgExpression *right = nullptr) const;

  // object(arguments), where the object belongs to a class
  SgExpression *buildCall(SgExpression *object, SgExprListExp *arguments) const;

  // What "->" is applied to: the object itself, if it is a pointer, or the
  // result of its operator->()
  SgExpression *buildArrowBase(SgExpression *object) const;

private:
  const DirectiveNames names_;
};

#endif
