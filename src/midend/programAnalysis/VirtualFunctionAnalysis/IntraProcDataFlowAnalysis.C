#ifndef TEMPLATE_ONLY
#include "sage3basic.h"
#endif
#include "IntraProcDataFlowAnalysis.h"

#include <limits>
#include <set>
#include <unordered_map>
#include <vector>

template <class Node, class Data>
IntraProcDataFlowAnalysis<Node, Data>::IntraProcDataFlowAnalysis(
    SgNode *_head) {
  head = _head;
}

namespace {
// Orders the nodes of a flow graph, given as successor lists, so that a node
// follows all of its predecessors except along the back edge of a loop, and
// the nodes of a loop, nested ones included, are contiguous.  This is the weak
// topological order of F. Bourdoncle, "Efficient chaotic iteration strategies
// with widenings" (1993).
class FlowOrder {
  const std::vector<std::vector<size_t>> &successors;

  // The depth-first number of each node: 0 before its visit, and past every
  // other number once it is placed.
  std::vector<size_t> number;
  static constexpr size_t placed = std::numeric_limits<size_t>::max();
  size_t visits = 0;

  // The nodes visited but not placed.
  std::vector<size_t> open;

  // The nodes placed, last one first.
  std::vector<size_t> reversed;

  // Places node and all it reaches, unless node belongs to a loop entered
  // earlier.  Returns the smallest number that node reaches among open nodes.
  size_t visit(size_t node) {
    open.push_back(node);
    const size_t own = number[node] = ++visits;
    size_t head = own;
    bool isLoop = false;
    for (size_t successor : successors[node]) {
      const size_t reached =
          number[successor] == 0 ? visit(successor) : number[successor];
      if (reached <= head) {
        head = reached;
        isLoop = true;
      }
    }
    if (head != own)
      return head;
    number[node] = placed;
    while (open.back() != node) {
      number[open.back()] = 0;
      open.pop_back();
    }
    open.pop_back();
    // The rest of the loop that node heads, ordered without its back edges.
    if (isLoop)
      for (size_t successor : successors[node])
        if (number[successor] == 0)
          visit(successor);
    reversed.push_back(node);
    return head;
  }

public:
  explicit FlowOrder(const std::vector<std::vector<size_t>> &_successors)
      : successors(_successors), number(_successors.size(), 0) {
    for (size_t node = 0; node < successors.size(); ++node)
      if (number[node] == 0)
        visit(node);
  }

  std::vector<size_t> getOrder() const {
    return {reversed.rbegin(), reversed.rend()};
  }
};
} // namespace

// A worklist solver: every node is visited at least once, and again only when
// the output of one of its predecessors changes.  The next node is always the
// pending one that comes first in the flow order, so that a change reaches a
// node through all of its paths, and a loop settles, before the solver goes on
// to what follows.  It stops when every node's output is the transfer of the
// meet of its predecessors' outputs.
template <class Node, class Data>
void IntraProcDataFlowAnalysis<Node, Data>::run() {
  const std::vector<Node *> nodes = getAllNodes();
  std::unordered_map<Node *, size_t> indices;
  for (size_t index = 0; index < nodes.size(); ++index)
    indices.emplace(nodes[index], index);
  std::vector<std::vector<Node *>> predecessors;
  std::vector<std::vector<size_t>> successors(nodes.size());
  for (size_t index = 0; index < nodes.size(); ++index) {
    predecessors.push_back(getPredecessors(nodes[index]));
    for (Node *pred : predecessors.back()) {
      const auto listed = indices.find(pred);
      if (listed != indices.end())
        successors[listed->second].push_back(index);
    }
  }
  const std::vector<size_t> order = FlowOrder(successors).getOrder();
  std::vector<size_t> position(nodes.size());
  std::set<size_t> pending;
  for (size_t place = 0; place < order.size(); ++place) {
    position[order[place]] = place;
    pending.insert(pending.end(), place);
  }
  while (!pending.empty()) {
    const size_t index = order[*pending.begin()];
    pending.erase(pending.begin());
    Node *cur = nodes[index];
    Data inOrig = getCFGInData(cur);
    const std::vector<Node *> &preds = predecessors[index];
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
    for (size_t successor : successors[index])
      pending.insert(position[successor]);
  }
}
