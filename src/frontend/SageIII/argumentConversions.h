#ifndef REX_ARGUMENT_CONVERSIONS_H
#define REX_ARGUMENT_CONVERSIONS_H

#include "Cxx_Grammar.h"

#include <algorithm>
#include <memory>
#include <vector>

// An argument of a call, or the object whose member function is called
struct CallArgument {
  // The type includes a reference only if the expression is the result of a
  // function that returns one.
  SgType *type;
  bool is_lvalue;
  bool is_null_pointer_constant;
  // The type in arithmetic, if the argument is a bit-field
  SgType *promoted_bit_field = nullptr;

  explicit CallArgument(SgExpression *expression);
  // The result of a function
  explicit CallArgument(SgType *result);
  // The literal 0
  static CallArgument zero();
};
using CallArguments = std::vector<CallArgument>;

struct TypeQualifiers {
  bool is_const = false;
  bool is_volatile = false;

  static TypeQualifiers of(SgType *type);
  bool includes(const TypeQualifiers &other) const {
    return (is_const || !other.is_const) && (is_volatile || !other.is_volatile);
  }
};

// How C++ converts an argument to the type of a parameter. The best function of
// an overload set is the one with the best conversions.
class ArgumentConversion {
public:
  // The node tells the size of the types.
  static ArgumentConversion
  toParameter(SgType *parameter, const CallArgument &argument, SgNode *target);
  // The class has the function as a member, which can be a base class of the
  // object's class.
  static ArgumentConversion toObject(SgFunctionType *function,
                                     SgClassDefinition *definition,
                                     const CallArgument &object);
  // A static function doesn't use its object. This conversion is neither better
  // nor worse than others.
  static ArgumentConversion toUnusedObject();

  bool isPossible() const { return rank_ != Rank::none; }
  // Only C++ knows whether an instance of a template can convert the argument,
  // and only the compiler, whether it converts a vector.
  bool isCertain() const { return is_certain_; }
  // Whether the parameter is a reference to the argument itself, or to what a
  // conversion function returns
  bool bindsDirectly() const;
  // Two conversions can be equally good.
  bool isBetterThan(const ArgumentConversion &other) const;
  // Null if no conversion function is used
  SgFunctionDeclaration *conversionFunction() const;

private:
  // From the worst to the best one
  enum class Rank {
    none,
    ellipsis,
    // Through a constructor or a conversion function
    user_defined,
    conversion,
    promotion,
    exact
  };
  enum class Binding {
    none,
    // A member function without "&" or "&&" takes any object.
    object,
    unused_object,
    lvalue_reference,
    rvalue_reference
  };

  static ArgumentConversion toEllipsis();
  // Without the constructors and conversion functions of classes
  static ArgumentConversion
  standard(SgType *parameter, const CallArgument &argument, SgNode *target);
  void convertPointer(SgPointerType *to, SgType *from,
                      bool is_null_pointer_constant);
  void convertValue(SgType *to, SgType *from, const CallArgument &argument,
                    SgNode *target);
  // Refuses an argument that the reference can't refer to. A related argument
  // has the type of the parameter apart from qualifiers, or a derived one. The
  // reference can refer to it if it is also compatible.
  void bind(const TypeQualifiers &source, bool is_lvalue, bool is_related,
            bool is_compatible);
  // Uses the best conversion function of the class and its base classes.
  void useConversionFunction(SgType *parameter, const CallArgument &argument,
                             SgNode *target);
  // Uses the best constructor of the parameter's class.
  void useConstructor(SgType *parameter, const CallArgument &argument,
                      SgNode *target);

  Rank rank_ = Rank::none;
  Binding binding_ = Binding::none;
  // The type of the parameter without a reference and its qualifiers
  SgType *type_ = nullptr;
  TypeQualifiers qualifiers_;
  // Whether the reference is one to the argument
  bool is_direct_ = false;
  // Whether what a pointer refers to gets more qualifiers
  bool adds_qualifiers_ = false;
  // Whether the enumeration of the argument has this type as its fixed one
  bool is_enumeration_to_underlying_ = false;
  bool is_pointer_to_bool_ = false;
  bool is_null_pointer_ = false;
  // Whether p3c knows how the argument is converted
  bool is_certain_ = true;
  // The constructor or the conversion function. Null if several are equally
  // good, or if it can be an instance of a template.
  SgMemberFunctionDeclaration *function_ = nullptr;
  // The conversion of its result
  std::shared_ptr<const ArgumentConversion> second_;
};

// One for each argument
using ArgumentConversions = std::vector<ArgumentConversion>;

bool isBeforeCxx20(SgNode *target);

// The type that a bit-field has in arithmetic, or null if the expression is
// none, or if its width doesn't matter
SgType *promotedBitField(SgExpression *expression);

// A template never has the parameters of an ordinary function.
bool haveSameParameters(SgFunctionDeclaration *first,
                        SgFunctionDeclaration *second);

// Whether a member function hides one of a base class that a using declaration
// names
bool isHiding(SgFunctionDeclaration *own, SgFunctionDeclaration *used);

// Whether one of the first conversions is better
bool isOneBetter(const ArgumentConversions &first,
                 const ArgumentConversions &second);

// Whether one of the first conversions is better and none is worse
bool areBetter(const ArgumentConversions &first,
               const ArgumentConversions &second);

// The function that is better than all others, or the end if there is none
template <typename Functions, typename IsBetter>
typename Functions::const_iterator bestFunction(const Functions &functions,
                                                IsBetter is_better) {
  return std::find_if(functions.begin(), functions.end(),
                      [&functions, &is_better](const auto &function) {
                        return std::all_of(
                            functions.begin(), functions.end(),
                            [&function, &is_better](const auto &other) {
                              return &function == &other ||
                                     is_better(function, other);
                            });
                      });
}

// The functions have a member "conversions".
template <typename Functions>
typename Functions::const_iterator bestFunction(const Functions &functions) {
  return bestFunction(functions, [](const auto &first, const auto &second) {
    return areBetter(first.conversions, second.conversions);
  });
}

// The functions of the object's class that convert it without a cast
std::vector<SgMemberFunctionDeclaration *>
usableConversionFunctions(const CallArgument &object);

// The type of the argument, or those that its class converts to without a cast.
// An object has a reference type.
SgTypePtrList convertedTypes(const CallArgument &argument);

// Calls the conversion function, which the source doesn't write.
SgExpression *convertObject(SgExpression *object,
                            SgFunctionDeclaration *conversion);

// The operands of "?:" have different types, and one of them is a class.
// Returns the types that either operand can be converted to because the other
// one has it. If it is only one, as in a valid expression, the operand becomes
// the call of the conversion function that it needs.
SgTypePtrList convertConditionalOperands(SgExpression *&first,
                                         SgExpression *&second, SgNode *target);

// The type to which both pointers can be converted, such as "const int *const
// *" for "int **" and "const int **", or null. Arrays and functions count as
// pointers to their elements and to themselves.
SgPointerType *compositePointerType(SgType *first, SgType *second,
                                    SgNode *target);

#endif
