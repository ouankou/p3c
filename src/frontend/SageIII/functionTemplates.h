#ifndef REX_FUNCTION_TEMPLATES_H
#define REX_FUNCTION_TEMPLATES_H

#include "argumentConversions.h"
#include "directiveNames.h"

#include <optional>

// Whether the function has template parameters of its own
bool isFunctionTemplate(SgFunctionDeclaration *function);

// The types of a function for a call of it
struct CallSignature {
  // The type of the parameter for each argument, or SgTypeEllipse
  SgTypePtrList parameters;
  // SgTypeDependent if it isn't clear what the instance of a template returns
  SgType *result;
};

// The result is empty if the function doesn't take so many arguments. The block
// is the one that declares the function, or null.
//
// For a function template, these are the types in the instance that C++ would
// make. Sage knows an instance only if the program uses it, and deduces no
// template arguments. This is enough to tell whether an instance could be
// better than another function: where the type of a parameter isn't clear, it
// is the best one that the argument can have. The result is also empty if there
// is no instance, because the arguments don't fit or don't determine a template
// argument.
std::optional<CallSignature>
signatureForArguments(SgFunctionDeclaration *function,
                      const CallArguments &arguments,
                      const DirectiveNames &names, SgScopeStatement *block);

// Whether an instance of the template, a conversion function, can return the
// type
bool canConvertTo(SgFunctionDeclaration *conversion, SgType *type);

#endif
