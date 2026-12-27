#include "nodeQuery.h"

using namespace std;

namespace NodeQuery {

namespace {

SgType *asTypeNodeFromAstPool(SgNode *candidate) {
  if (candidate == NULL) {
    return NULL;
  }

  // returnDataMemberPointers() can include non-AST payload values.
  // querySolverGrammarElementFromVariantVector only supports real AST nodes,
  // so gate casts through the node memory-pool index.
  if (SgNode::variantFromPool(candidate) == static_cast<VariantT>(0)) {
    return NULL;
  }

  // Pool membership does not guarantee object liveness.
  if (!SgNode::isLiveNode(candidate)) {
    return NULL;
  }

  return isSgType(candidate);
}

bool variantRepresentsTypeNode(VariantT variant) {
  ROSE_ASSERT(static_cast<unsigned>(variant) <
              static_cast<unsigned>(V_SgNumVariants));
  return (rose_ClassHierarchyCastTable[variant][SgType::static_variant >> 3] &
          (1 << (SgType::static_variant & 7))) != 0;
}

// The kinds of nodes that a query looks for
class VariantFilter {
public:
  explicit VariantFilter(const VariantVector &variants)
      : selected(V_SgNumVariants) {
    for (VariantT variant : variants) {
      selected.at(variant) = true;
      types = types || variantRepresentsTypeNode(variant);
    }
  }

  bool selects(const SgNode *node) const { return selected[node->variantT()]; }
  bool selectsTypes() const { return types; }

private:
  std::vector<bool> selected;
  bool types = false;
};

} // namespace

static void *querySolverGrammarElementFromVariantVector(
    SgNode *astNode, const VariantFilter &filter,
    NodeQuerySynthesizedAttributeType *returnNodeList) {
  // This function extracts type nodes that would not be traversed so that they
  // can accumulated to a list.  The specific nodes collected into the list is
  // controlled by the filter.

  ROSE_ASSERT(astNode != NULL && returnNodeList != NULL);

  if (filter.selects(astNode))
    returnNodeList->push_back(astNode);

  if (filter.selectsTypes()) {
    vector<SgNode *> succContainer = astNode->get_traversalSuccessorContainer();
    for (const auto &member : astNode->returnDataMemberPointers()) {
      SgType *type = asTypeNodeFromAstPool(member.first);
      if (type == NULL || std::find(succContainer.begin(), succContainer.end(),
                                    type) != succContainer.end())
        continue;

      for (SgType *internalType : type->getInternalTypes()) {
        ROSE_ASSERT(internalType != NULL);
        if (filter.selects(internalType))
          returnNodeList->push_back(internalType);
      }
    }
  }

  return NULL;
}

} // namespace NodeQuery
