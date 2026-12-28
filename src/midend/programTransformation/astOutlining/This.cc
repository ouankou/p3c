/*!
 *  \file ASTtools/This.hh
 *
 *  \brief Implements routines to assist in variable symbol analysis
 *  and manipulation.
 */

// tps (01/14/2010) : Switching from rose.h to sage3.
#include "This.hh"

#include "sage3basic.h"

#include <algorithm>

// ========================================================================

using namespace std;

// ========================================================================

bool ASTtools::belongsToNestedClass(const SgNode *node,
                                    const SgStatement *root) {
  for (; node != root; node = node->get_parent()) {
    ASSERT_not_null(node);
    if (auto *record = isSgClassDefinition(node))
      if (record->get_declaration()->get_class_type() !=
          SgClassDeclaration::e_lambda_closure)
        return true;
  }
  return false;
}

bool ASTtools::copiesObjectIntoLambda(const SgStatement *root) {
  ThisExprSet_t expressions;
  collectThisExpressions(root, expressions);
  return std::any_of(
      expressions.begin(), expressions.end(), [](const SgThisExp *expression) {
        auto *capture = isSgLambdaCapture(expression->get_parent());
        return capture != nullptr &&
               capture->get_capture_variable() == expression &&
               !capture->get_capture_by_reference();
      });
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
