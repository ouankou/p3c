#include "rose.h"

#include <map>
#include <string>

// An elaborated use of a class template specialization writes the class-key
// of the declaration it names: `struct`, `class` or `union`.
int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);

  const std::map<std::string, std::string> expected = {
      {"rex_box_pointer", "struct rex_box<int> *rex_box_pointer"},
      {"rex_cell_pointer", "class rex_cell<int> *rex_cell_pointer"},
      {"rex_either_pointer", "union rex_either<int> *rex_either_pointer"},
      {"rex_mixed_pointer", "struct rex_mixed<int> *rex_mixed_pointer"},
      {"box", "struct rex_box<int> box"}};
  std::size_t checked = 0;
  for (SgNode *node :
       NodeQuery::querySubTree(project, V_SgVariableDeclaration)) {
    SgVariableDeclaration *declaration = isSgVariableDeclaration(node);
    ROSE_ASSERT(declaration != nullptr);
    const std::string name =
        declaration->get_variables().front()->get_name().getString();
    const auto found = expected.find(name);
    if (found == expected.end()) {
      continue;
    }
    const std::string text = declaration->unparseToString();
    if (text.find(found->second) == std::string::npos) {
      fprintf(stderr,
              "REX_TEST_FAILURE[instantiation-class-key]: %s unparsed as "
              "\"%s\"\n",
              name.c_str(), text.c_str());
      return 2;
    }
    ++checked;
  }
  ROSE_ASSERT(checked == expected.size());

  AstTests::runAllTests(project);
  return backend(project);
}
