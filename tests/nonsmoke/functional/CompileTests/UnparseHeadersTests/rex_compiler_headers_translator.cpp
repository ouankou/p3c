// p3c only translates the declarations of the compiler's own headers that the
// program needs, and all declarations of other headers, if it writes headers.
// So it can't write a header of the compiler.

#include "rose.h"

#include <algorithm>
#include <string>
#include <vector>

static bool hasFunction(SgProject *project, const std::string &name) {
  const auto functions =
      NodeQuery::querySubTree(project, V_SgFunctionDeclaration);
  return std::any_of(functions.begin(), functions.end(), [&](SgNode *node) {
    return isSgFunctionDeclaration(node)->get_name() == name;
  });
}

int main(int argc, char **argv) {
  ROSE_ASSERT(argc > 2);
  const std::string mode = argv[1];
  std::vector<std::string> arguments(argv, argv + argc);
  arguments.erase(arguments.begin() + 1);
  SgProject *project = frontend(arguments);
  SgSourceFile *source = isSgSourceFile(project->get_fileList().front());
  ROSE_ASSERT(source != nullptr);
  const SgStringList &headers = source->get_frontendCompilerIncludePathList();
  const auto has_header = [&](const std::string &name) {
    return std::any_of(headers.begin(), headers.end(),
                       [&](const std::string &path) {
                         return path.size() > name.size() &&
                                path.compare(path.size() - name.size(),
                                             name.size(), name) == 0;
                       });
  };

  if (mode == "translated") {
    ROSE_ASSERT(has_header("/vector") && has_header("/stdlib.h"));
    ROSE_ASSERT(!has_header("/rex_library.h"));
    ROSE_ASSERT(!has_header("/rex_library_types.h"));
    ROSE_ASSERT(hasFunction(project, "rex_library_value"));
    ROSE_ASSERT(hasFunction(project, "rex_library_unused"));
    // <vector> includes the header with this template.
    ROSE_ASSERT(!hasFunction(project, "swap_ranges"));
    return 0;
  }

  ROSE_ASSERT(mode == "changed");
  for (SgNode *node :
       NodeQuery::querySubTree(project, V_SgNamespaceDeclarationStatement)) {
    SgStatement *part = isSgStatement(node);
    const std::string path =
        part->get_startOfConstruct()->get_physical_filename();
    if (std::find(headers.begin(), headers.end(), path) == headers.end())
      continue;
    part->set_isModified(true);
    return backend(project);
  }
  return 1;
}
