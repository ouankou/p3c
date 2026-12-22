

#include "rose.h"

using namespace std;

class DeleteAST : public SgSimpleProcessing
   {
     public:
      //! Required traversal function
          void visit (SgNode* node);
   };

void
DeleteAST::visit(SgNode* node)
   {
     delete node;
   }

void DeleteSgTree( SgNode* root)
{
  DeleteAST deleteTree;
  deleteTree.traverse(root,postorder);
}

// The type tables and the types in them are shared by every program, so they
// outlive a deleted project.  Every other node belongs to the program.
static bool ownedBySharedTypeTables(SgNode *node) {
  SgNode *root = node;
  for (std::size_t depth = 0; root->get_parent() != nullptr; ++depth) {
    ROSE_ASSERT(depth < 1000 && SgNode::isLiveNode(root->get_parent()));
    root = root->get_parent();
  }
  return isSgTypeTable(root) != nullptr ||
         isSgFunctionTypeTable(root) != nullptr || isSgType(root) != nullptr;
}

int main(int argc, char** argv) {


  //DeleteAST
  //QueryMemoryPool all nodes
  //    num

  SgProject* project = frontend(argc,argv);
  ROSE_ASSERT(project);

  DeleteSgTree(project);

  // Deleting the project deletes every node of the program.
  VariantVector allNodes = V_SgNode;
  for (SgNode *node : NodeQuery::queryMemoryPool(allNodes)) {
    if (!ownedBySharedTypeTables(node)) {
      std::cerr << "Node " << node->class_name() << " outlives its program"
                << std::endl;
      ROSE_ABORT();
    }
  }

  std::cout << "Statistics" << std::endl;
  std::cout << AstNodeStatistics::IRnodeUsageStatistics() << std::endl;
  std::cout << "End Statistics" << std::endl;

  VariantVector vv1 = V_SgNode;
  vector<SgNode*> vec = NodeQuery::queryMemoryPool(vv1);
  std::cout << "Number of nodes before deleting: " <<
    vec.size() << std::endl;

  vector<SgNode*>::const_iterator it = vec.begin();
  for (;it!=vec.end();++it) {
    SgNode* node = *it;
    ROSE_ASSERT(node);
    // The shared type tables own some of the nodes left, such as a type's
    // index symbol, and deleting an owner deletes them, so an entry of this
    // list may already be gone.
    if (SgNode::isLiveNode(node))
      delete node;
  }

  std::cout << "Number of nodes after deleting in Memory pool: " <<
    NodeQuery::queryMemoryPool(vv1).size() << std::endl;
  ROSE_ASSERT(NodeQuery::queryMemoryPool(vv1).empty());

  // project = frontend(argc,argv);
  // ROSE_ASSERT(project);


}
