/**
 *  \file ASTtools.hh
 *  \brief Higher-level AST manipulation support routines.
 *  \author Chunhua Liao <liaoch@cs.uh.edu>
 *
 *  This implementation was extracted by Liao from his ROSE
 *  OpenMP_Translator project.
 */

#if !defined(INC_ASTTOOLS_HH)
#define INC_ASTTOOLS_HH //! ASTtools.hh included.

#include "rosedll.h"

#include "Cxx_Grammar.h"

#include <functional>
#include <set>

#include <string>

#include <vector>

namespace ASTtools {
//! Stable ordering for variable symbols used by outlining/lowering interfaces.
struct ROSE_DLL_API VarSymLess {
  bool operator()(const SgVariableSymbol *lhs,
                  const SgVariableSymbol *rhs) const;
};

//! Stores a collection of SgVariableSymbols (var syms).
typedef std::set<const SgVariableSymbol *, VarSymLess> VarSymSet_t;

//! Search for the first surrounding function definition.
ROSE_DLL_API const SgFunctionDefinition *findFirstFuncDef(const SgStatement *s);

//! Return the canonical declaration that identifies a function family.
ROSE_DLL_API SgFunctionDeclaration *
canonicalFunctionFamilyDeclaration(SgFunctionDeclaration *declaration);

//! Return true when two declarations belong to the same function family.
ROSE_DLL_API bool sameFunctionFamily(SgFunctionDeclaration *lhs,
                                     SgFunctionDeclaration *rhs);

//! Return true when \a function is \a owner or is lexically nested in it,
//! such as a member of one of its local classes, so that the owner's local
//! types are visible there.
ROSE_DLL_API bool isLexicallyWithinFunction(SgFunctionDeclaration *function,
                                            SgFunctionDeclaration *owner);

//! Return the function that lexically owns a function-local named type.
ROSE_DLL_API SgFunctionDeclaration *functionOwningHiddenNamedType(SgType *type);

//! The class that a type is a member of, if any
ROSE_DLL_API SgType *classAround(SgType *type);

using DeclarationTest = std::function<bool(SgDeclarationStatement *)>;

//! Whether the name of a type, of one of its parts, or in a bound or template
//! argument leads to a declaration that passes the test
ROSE_DLL_API bool namesDeclaration(SgType *type,
                                   const DeclarationTest &matches);

//! Whether a template argument names such a declaration, or depends on a
//! parameter of such a template
ROSE_DLL_API bool dependsOnDeclaration(const SgTemplateArgument *argument,
                                       const DeclarationTest &matches);

//! The template arguments of an instance, or of a name such as `vector<local>`.
//! They include those that the source doesn't write.
ROSE_DLL_API const SgTemplateArgumentPtrList &
allTemplateArguments(const SgDeclarationStatement *instance);

//! Returns the statement at file scope that is or contains a node.
ROSE_DLL_API SgStatement *statementAtFileScope(SgNode *node);

//! The variables that lambdas copy or name in their lists of captures.  They
//! have to stay variables: the list can't have an expression such as `*x`, and
//! `[=]` would copy the pointer instead of the value.
ROSE_DLL_API std::set<const SgInitializedName *>
capturedVariables(SgNode *tree);

//! Whether a type names something from inside the statement at file scope
//! around a node, so that the code in front of that statement can't use the
//! type
ROSE_DLL_API bool namesDeclarationAround(SgType *type, SgNode *node);

//! Whether a type, variable or class template is defined by the statement at
//! file scope around a region, so that the code ahead of it can't use the
//! name.  This isn't so for declarations of functions.
ROSE_DLL_API bool isUndeclaredInFront(SgDeclarationStatement *declaration,
                                      SgNode *region);

//! Whether the code ahead of the statement at file scope around a region can't
//! name a type for this reason, or because the type names a typedef of the
//! function
ROSE_DLL_API bool namesUndeclaredInFront(SgType *type, SgNode *region);

//! Returns the parameters of a function as the source writes them if \a node is
//! a function that has them apart from its other parameters, or null.
ROSE_DLL_API SgFunctionParameterList *writtenParameters(SgNode *node);

//! Returns the arguments that a type gives a class template.
std::vector<SgTemplateArgument *> templateArgumentsOf(SgType *type);

//! Returns the bound of an array, the operand of `decltype` or `typeof`, or the
//! values among the arguments of a template.
std::vector<SgExpression *> expressionsOf(SgType *type);

//! Returns the constant whose source is or contains \a written, or null.
SgValueExp *evaluatedConstant(SgNode *written);

//! Lets \a name be written with all qualifiers of its declaration, and with the
//! `::` ahead of them if it has to begin at the global scope.
void writeWholeQualifier(SgNonrealRefExp *name, bool from_global_scope = false);

//! Writes what the macros around \a expression stand for.  Their text doesn't
//! fit any more if the expression changes.
void expandMacrosAround(SgExpression *expression);

//! Returns the nodes that the source under \a root consists of.  In addition to
//! the nodes that a traversal visits, these are the original expressions of
//! folded constants, the expressions in types and the written parameters.
ROSE_DLL_API std::vector<SgNode *> writtenNodes(SgNode *root);

//! Returns the function around a node that no other function contains, or null.
//! Lambdas and local classes have functions inside of it.
SgFunctionDeclaration *outermostFunction(SgNode *node);

//! Returns the functions around the regions that no other function contains.
std::vector<SgFunctionDefinition *>
outermostFunctions(const std::vector<SgStatement *> &regions);

//! Returns 'true' if the specified type is a 'const' object.
bool isConstObj(const SgType *type);

//! The names of the template parameters that the code under a node uses, also in
//! its types
std::set<std::string> namedTemplateParameters(SgNode *root);

//! The name of a template parameter, or an empty string
std::string templateParameterName(const SgTemplateParameter *param);

//! Collect variables suitable for using pointer dereferencing
ROSE_DLL_API void collectPointerDereferencingVarSyms(const SgStatement *s,
                                                     VarSymSet_t &pdSyms);

/*!
 *  \brief Returns 'true' <==> 's' is the conditional selector of some
 *  'switch' statement.
 */
bool isSwitchCond(const SgStatement *s);

/*!
 *  \brief Returns 'true' <==> 's' is the condition of some 'if'
 *  statement.
 */
bool isIfCond(const SgStatement *s);

/*!
 *  \brief Returns 'true' <==> 's' is the condition of some 'while' or
 *  'do ... while' statement.
 */
bool isWhileCond(const SgStatement *s);

//! Declares each member of a group by itself.
void separateDeclarations(SgDeclarationGroupStatement *group);

//! Declares a variable or type by itself in a block, so that other statements
//! can stand directly in front of it.  It moves out of the head of a `for`.
void separateDeclaration(SgDeclarationStatement *declaration);

//! Lets C code take the address of a variable, which the storage class
//! `register` forbids. Without the name of a register it is only a hint.
void removeRegisterHint(SgInitializedName *variable);

//! Convert a node's location to a string-friendly form.
std::string toStringFileLoc(const SgLocatedNode *n);

} // namespace ASTtools

#endif // !defined(INC_ASTTOOLS_HH)

// eof
