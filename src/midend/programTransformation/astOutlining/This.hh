/*!
 *  \file ASTtools/This.hh
 *
 *  \brief Implements routines to assist in variable symbol analysis
 *  and manipulation.
 */

#if !defined(INC_ASTTOOLS_THIS_HH)
//! ASTtools/This.hh included.
#define INC_ASTTOOLS_THIS_HH

#include <set>

class SgBasicBlock;
class SgMemberFunctionType;
class SgNode;
class SgPointerType;
class SgStatement;
class SgThisExp;
class SgType;
class SgVariableDeclaration;

namespace ASTtools {
//! Stores a list of 'this' expressions.
typedef std::set<const SgThisExp *> ThisExprSet_t;

//! Collect 'this' expressions.
void collectThisExpressions(const SgStatement *root, ThisExprSet_t &exprs);

//! Whether a class that `root` contains, other than the one of a lambda, has
//! the object that `node` uses.
bool belongsToNestedClass(const SgNode *node, const SgStatement *root);

//! Whether a lambda in `root` captures `*this`. No variable can take the place
//! of the object that its body names.
bool copiesObjectIntoLambda(const SgStatement *root);

//! The type of `this` in a member function of an object
SgPointerType *buildThisPointerType(SgType *object,
                                    const SgMemberFunctionType *function);

//! Makes the body of a member function use a pointer to the object: in place of
//! `this`, and for the members that are named without an object.
void replaceThis(SgBasicBlock *body, SgVariableDeclaration *pointer);

} // namespace ASTtools

#endif // !defined(INC_ASTTOOLS_THIS_HH)

// eof
