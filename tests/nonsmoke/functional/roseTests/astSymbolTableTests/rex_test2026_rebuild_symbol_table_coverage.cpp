#include "rose.h"

#include <cstring>
#include <string>
#include <vector>

namespace {

std::string takeCheckMode(int &argc, char **argv) {
  std::string mode;
  std::vector<char *> filtered;
  filtered.reserve(argc);
  filtered.push_back(argv[0]);

  const char prefix[] = "--rex-copy-check=";
  for (int i = 1; i < argc; ++i) {
    if (std::strncmp(argv[i], prefix, sizeof(prefix) - 1) == 0) {
      mode = argv[i] + sizeof(prefix) - 1;
      continue;
    }
    filtered.push_back(argv[i]);
  }

  argc = static_cast<int>(filtered.size());
  for (int i = 0; i < argc; ++i) {
    argv[i] = filtered[i];
  }
  argv[argc] = nullptr;
  return mode;
}


void requireNode(SgNode *root, VariantT variant) {
  Rose_STL_Container<SgNode *> nodes = NodeQuery::querySubTree(root, variant);
  ROSE_ASSERT(!nodes.empty());
}

SgGlobal *firstGlobalScope(SgProject *project) {
  ROSE_ASSERT(project != nullptr);
  ROSE_ASSERT(project->numberOfFiles() > 0);
  SgSourceFile *source_file = isSgSourceFile(&project->get_file(0));
  ROSE_ASSERT(source_file != nullptr);
  SgGlobal *global = source_file->get_globalScope();
  ROSE_ASSERT(global != nullptr);
  return global;
}

void checkDeclarationScope(SgProject *project) {
  requireNode(project, V_SgDeclarationScope);
  requireNode(project, V_SgNonrealDecl);

  SgNonrealDecl *target = nullptr;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgNonrealDecl)) {
    SgNonrealDecl *decl = isSgNonrealDecl(node);
    if (decl != nullptr && decl->get_name() == "TT") {
      target = decl;
      break;
    }
  }
  ROSE_ASSERT(target != nullptr);

  SgDeclarationScope *owner_scope = isSgDeclarationScope(target->get_parent());
  ROSE_ASSERT(owner_scope != nullptr);

  ROSE_ASSERT(owner_scope->lookup_nonreal_symbol(target->get_name(), nullptr,
                                                 nullptr) != nullptr);
}

void checkOpenMP(SgProject *project) {
  requireNode(project, V_SgOmpDeclareMapperStatement);
  requireNode(project, V_SgOmpDeclareSimdStatement);
  requireNode(project, V_SgOmpDeclareVariantStatement);
  requireNode(project, V_SgOmpDeclareTargetStatement);
  requireNode(project, V_SgOmpEndDeclareTargetStatement);
  requireNode(project, V_SgOmpThreadprivateStatement);
  requireNode(project, V_SgOmpAllocateStatement);
  requireNode(project, V_SgOmpRequiresStatement);
  requireNode(project, V_SgOmpTaskwaitStatement);

  SgGlobal *global = firstGlobalScope(project);
  ROSE_ASSERT(global->lookup_variable_symbol("rex_test2026_global") != nullptr);
  ROSE_ASSERT(global->lookup_function_symbol("rex_test2026_simd") != nullptr);
}

} // namespace

int main(int argc, char *argv[]) {
  const std::string mode = takeCheckMode(argc, argv);
  ROSE_ASSERT(!mode.empty());

  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);
  project->skipfinalCompileStep(true);

  SgProject *copy = SageInterface::deepCopy(project);
  ROSE_ASSERT(copy != nullptr && copy != project);
  for (SgProject *root : {project, copy}) {
    if (mode == "declaration-scope") {
      checkDeclarationScope(root);
    } else if (mode == "openmp") {
      checkOpenMP(root);
    } else {
      ROSE_ABORT();
    }
    SageInterface::validateSymbolOwnership(root);
    AstTests::runAllTests(root);
  }
  SageInterface::deepDelete(copy);
  AstTests::runAllTests(project);

  return 0;
}
