#include "rose.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

// Every template argument of the input names a variable of the scope that
// declares it: "local" and "other" belong to functions.  The output has the
// parentheses of the input.

namespace {

struct Arguments : ROSE_VisitTraversal {
  size_t locals = 0;
  bool failed = false;

  void visit(SgNode *node) override {
    if (isSgTemplateArgument(node) == nullptr)
      return;
    for (SgNode *found : NodeQuery::querySubTree(node, V_SgVarRefExp))
      checkScope(isSgVarRefExp(found)->get_symbol()->get_declaration());
  }

  void checkScope(SgInitializedName *variable) {
    const std::string name = variable->get_name().getString();
    if (name != "local" && name != "other")
      return;
    ++locals;
    if (isSgBasicBlock(variable->get_scope()) == nullptr) {
      failed = true;
      std::cerr << name << " is in a " << variable->get_scope()->class_name()
                << '\n';
    }
  }
};

size_t count(const std::string &file, const std::string &text) {
  std::ifstream stream(file);
  const std::string content{std::istreambuf_iterator<char>(stream), {}};
  size_t result = 0;
  for (size_t place = content.find(text); place != std::string::npos;
       place = content.find(text, place + 1))
    ++result;
  return result;
}

} // namespace

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr && frontendExitStatus(project) == 0);
  Arguments arguments;
  arguments.traverseMemoryPool();
  if (arguments.failed || arguments.locals == 0)
    return 1;
  if (int status = backend(project))
    return status;

  SgFile *file = project->get_fileList().front();
  const std::string input = file->getFileName();
  const std::string output = file->get_unparse_output_filename();
  const size_t parentheses = count(output, "<(");
  std::cout << arguments.locals << " local variables, " << parentheses
            << " arguments in parentheses\n";
  return parentheses == count(input, "<(") && count(output, "<((") == 0 ? 0 : 1;
}
