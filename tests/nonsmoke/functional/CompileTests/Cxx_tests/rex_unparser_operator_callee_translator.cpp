#include "rose.h"

#include <map>
#include <string>

// A call written with operator syntax prints its operator; its callee, printed
// alone, is the reference the AST holds and names the operator function.
int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);

  const std::map<std::string, std::string> callees = {
      {"a + b", "a.operator+"}, {"-a", "a.operator-"}, {"a * b", "operator*"}};
  std::size_t checked = 0;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgFunctionCallExp)) {
    SgFunctionCallExp *call = isSgFunctionCallExp(node);
    ROSE_ASSERT(call != nullptr);
    if (!call->get_uses_operator_syntax()) {
      continue;
    }
    const std::string text = call->unparseToString();
    const auto found = callees.find(text);
    if (found == callees.end()) {
      continue;
    }
    const std::string callee = call->get_function()->unparseToString();
    if (callee != found->second) {
      fprintf(stderr,
              "REX_TEST_FAILURE[operator-callee]: callee of \"%s\" unparsed "
              "as \"%s\"\n",
              text.c_str(), callee.c_str());
      return 2;
    }
    ++checked;
  }
  if (checked != callees.size()) {
    fprintf(stderr,
            "REX_TEST_FAILURE[operator-callee]: checked %zu of %zu operator "
            "calls\n",
            checked, callees.size());
    return 2;
  }

  AstTests::runAllTests(project);
  return backend(project);
}
