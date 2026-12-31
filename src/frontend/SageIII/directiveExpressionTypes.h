#ifndef DIRECTIVE_EXPRESSION_TYPES_H
#define DIRECTIVE_EXPRESSION_TYPES_H

#include "builtInOperators.h"

#include <cstddef>
#include <string>

// The types that C and C++ give the expressions in a directive. Clang doesn't
// look at directives, so the rules are here. Expressions without a type, such
// as the sum of two pointers, stop the compiler.
class DirectiveExpressionTypes {
public:
  using Operator = SgFunctionCallExp::source_operator_surface_enum;

  explicit DirectiveExpressionTypes(SgNode *directive)
      : directive_(directive) {}

  SgType *ofUnary(Operator operation, SgExpression *operand) const;
  // "n[a]" becomes "a[n]", as in the rest of the program.
  SgType *ofBinary(Operator operation, SgExpression *&lhs,
                   SgExpression *&rhs) const;
  // The name of the class in "std" that the built-in "<=>" returns
  std::string ofOrdering(SgExpression *lhs, SgExpression *rhs) const;
  SgType *ofAddress(SgExpression *operand) const;
  // An operand that needs a conversion function becomes a call of it.
  SgType *ofConditional(SgExpression *condition, SgExpression *&true_expression,
                        SgExpression *&false_expression) const;
  SgType *ofSection(SgExpression *base) const;
  // The object is the base of ".", or what the base of "->" points to.
  SgType *ofMember(SgType *object_type, SgExpression *member) const;
  SgType *ofCall(SgExpression *callee) const;
  // A string literal, whose length doesn't count the terminator
  SgType *ofString(size_t length) const;

  // "&Class::member" points to a member of any object, unless it is static.
  // Null if the operand is something else.
  static SgType *ofMemberPointer(SgExpression *operand);
  // The type of the value that an expression of the type refers to
  static SgType *valueType(SgType *type);
  // The pointer type of a pointer, or of an array or a function that is used as
  // one. Null for other types.
  static SgPointerType *decayedPointerType(SgType *type);
  // Whether only an instance of a template tells what an operator does with a
  // value of the type
  static bool isDependentValue(SgType *type);

private:
  SgType *arithmeticType(SgType *lhs, SgType *rhs) const;

  SgNode *directive_;
};

#endif
