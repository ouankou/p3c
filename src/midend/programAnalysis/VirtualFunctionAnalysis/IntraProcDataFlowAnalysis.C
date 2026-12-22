#ifndef TEMPLATE_ONLY
#include "sage3basic.h"
#endif
#include "IntraProcDataFlowAnalysis.h"

#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <vector>

template <class Node, class Data>
IntraProcDataFlowAnalysis<Node, Data>::IntraProcDataFlowAnalysis(
    SgNode *_head) {
  head = _head;
}

// A worklist solver: every node is visited once in the order getAllNodes
// gives, and afterwards only when the output of one of its predecessors
// changes.  It stops when every node's output is the transfer of the meet of
// its predecessors' outputs.
template <class Node, class Data>
void IntraProcDataFlowAnalysis<Node, Data>::run() {
  const std::vector<Node *> nodes = getAllNodes();
  std::unordered_map<Node *, std::vector<Node *>> predecessors;
  std::unordered_map<Node *, std::vector<Node *>> successors;
  for (Node *node : nodes) {
    std::vector<Node *> &preds = predecessors[node];
    preds = getPredecessors(node);
    for (Node *pred : preds)
      successors[pred].push_back(node);
  }
  std::deque<Node *> pending(nodes.begin(), nodes.end());
  std::unordered_set<Node *> queued(nodes.begin(), nodes.end());
  while (!pending.empty()) {
    Node *cur = pending.front();
    pending.pop_front();
    queued.erase(cur);
    Data inOrig = getCFGInData(cur);
    const std::vector<Node *> &preds = predecessors.at(cur);
    Data in = preds.empty() ? inOrig : Data{};
    // In[s] = Union of Out[p], where p is a predecessor of s.
    for (Node *pred : preds)
      in = meet_data(in, getCFGOutData(pred));
    if (in != inOrig)
      setCFGInData(cur, in);

    // Out[s] = Gen[s] Union (In[s] - Kill[s])
    Data outOrig = getCFGOutData(cur);
    applyCFGTransferFunction(cur);
    if (outOrig == getCFGOutData(cur))
      continue;
    const auto found = successors.find(cur);
    if (found != successors.end())
      for (Node *succ : found->second)
        if (queued.insert(succ).second)
          pending.push_back(succ);
  }
}
