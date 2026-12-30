#ifndef REX_BUILT_IN_OPERATORS_H
#define REX_BUILT_IN_OPERATORS_H

#include "argumentConversions.h"

#include <optional>
#include <vector>

// The built-in operators that take different operands
enum class BuiltInOperator {
  // ++ and --
  step,
  // With one operand
  plus,
  minus,
  complement,
  dereference,
  // With two operands. "integer" is one of %, &, |, ^, << and >>.
  add,
  subtract,
  multiply_or_divide,
  integer,
  order,
  equality,
  subscript,
  // The second and the third operand of "?:"
  conditional,
  // += and -=
  add_assign,
  // *= and /=
  multiply_assign,
  // %=, &=, |=, ^=, <<= and >>=
  integer_assign
};

// Null for operators that have no functions here, such as "&&"
std::optional<BuiltInOperator>
builtInOperator(SgFunctionCallExp::source_operator_surface_enum surface);

// In the overload resolution of C++, a built-in operator consists of functions
// with the types that its operands can have. An object of a class gets one of
// these types by a conversion function.
struct BuiltInFunction {
  SgTypePtrList parameters;
  ArgumentConversions conversions;
};

// The functions of the operator that take the operands. Functions that need
// more conversions than these are left out because they are never better.
std::vector<BuiltInFunction> builtInFunctions(BuiltInOperator operation,
                                              const CallArguments &operands,
                                              SgNode *target);

// ptrdiff_t: the signed type that corresponds to size_t
SgType *pointerDifferenceType(SgNode *target);

// The types of the operands of the operator. Those of objects are the ones that
// their conversion functions return.
SgTypePtrList builtInOperandTypes(BuiltInOperator operation,
                                  const SgExpressionPtrList &operands,
                                  SgNode *target);

#endif
