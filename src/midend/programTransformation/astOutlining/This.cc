/*!
 *  \file ASTtools/This.hh
 *
 *  \brief Implements routines to assist in variable symbol analysis
 *  and manipulation.
 */

// tps (01/14/2010) : Switching from rose.h to sage3.
#include "This.hh"

#include "sage3basic.h"

// ========================================================================

using namespace std;

// ========================================================================

// Whether a class that `root` contains, other than the one of a lambda, has the
// object that `expression` refers to.
static bool belongsToNestedClass(const SgThisExp *expression,
                                 const SgStatement *root) {
  for (const SgNode *node = expression; node != root;
       node = node->get_parent()) {
    ASSERT_not_null(node);
    if (auto *record = isSgClassDefinition(node))
      if (record->get_declaration()->get_class_type() !=
          SgClassDeclaration::e_lambda_closure)
        return true;
  }
  return false;
}

void ASTtools::collectThisExpressions(const SgStatement *root,
                                      ThisExprSet_t &exprs) {
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t E =
      NodeQuery::querySubTree(const_cast<SgStatement *>(root), V_SgThisExp);
  for (NodeList_t::const_iterator i = E.begin(); i != E.end(); ++i) {
    const SgThisExp *t = isSgThisExp(*i);
    ROSE_ASSERT(t);
    if (!belongsToNestedClass(t, root))
      exprs.insert(t);
  }
}

// eof
