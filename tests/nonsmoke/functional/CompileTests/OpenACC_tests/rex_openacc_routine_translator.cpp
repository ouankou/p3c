#include "rose.h"

#include "astJson/sageAstJson.h"

#include <fstream>
#include <string>
#include <vector>

// Each routine directive stands between declarations. It describes the
// function that its argument names or else the one behind it.

namespace {

std::string nameOf(SgNode *node) {
  if (auto *function = isSgFunctionDeclaration(node))
    return function->get_name().getString();
  if (auto *variable = isSgInitializedName(node))
    return variable->get_name().getString();
  return "";
}

// "function clause" for each directive. The name has parentheses if the
// directive has an argument.
std::vector<std::string> routines(SgSourceFile *file) {
  std::vector<std::string> result;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgAccRoutineStatement)) {
    auto *directive = isSgAccRoutineStatement(node);
    std::string name;
    if (SgExpression *routine = directive->get_routine()) {
      ROSE_ASSERT(routine->get_parent() == directive);
      SgSymbol *symbol = nullptr;
      if (auto *function = isSgFunctionRefExp(routine))
        symbol = function->get_symbol();
      else if (auto *member = isSgMemberFunctionRefExp(routine))
        symbol = member->get_symbol();
      else if (auto *variable = isSgVarRefExp(routine))
        symbol = variable->get_symbol();
      ROSE_ASSERT(symbol != nullptr);
      name = '(' + nameOf(symbol->get_symbol_basis()) + ')';
    } else {
      name = nameOf(SageInterface::getNextStatement(directive));
    }
    ROSE_ASSERT(directive->get_clauses().size() == 1);
    SgAccClause *clause = directive->get_clauses().front();
    ROSE_ASSERT(clause->get_parent() == directive);
    result.push_back(name + (isSgAccSeqClause(clause)      ? " seq"
                             : isSgAccVectorClause(clause) ? " vector"
                             : isSgAccGangClause(clause)   ? " gang"
                                                           : " ?"));
  }
  return result;
}

void requireRoutines(SgSourceFile *file) {
  const std::vector<std::string> expected =
      SageInterface::is_Cxx_language()
          ? std::vector<std::string>{"twice seq",       "(thrice) seq",
                                     "(half) vector",   "quarter seq",
                                     "(eighth) vector", "next seq",
                                     "(last) seq",      "set gang",
                                     "(find) seq",      "(previous) seq"}
          : std::vector<std::string>{"twice seq", "(thrice) seq", "fill gang",
                                     "(add) vector"};
  const std::vector<std::string> found = routines(file);
  if (found != expected) {
    for (const std::string &routine : found)
      std::cerr << routine << '\n';
    ROSE_ABORT();
  }
}

// The lines with directives
std::vector<std::string> directives(const std::string &path) {
  std::ifstream input(path);
  std::vector<std::string> result;
  for (std::string line; std::getline(input, line);)
    if (const std::size_t begin = line.find("#pragma acc");
        begin != std::string::npos)
      result.push_back(line.substr(begin));
  ROSE_ASSERT(!result.empty());
  return result;
}

SgSourceFile *onlyFile(SgProject *project) {
  ROSE_ASSERT(project->numberOfFiles() == 1);
  return isSgSourceFile(project->get_fileList().front());
}

} // namespace

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  AstTests::runAllTests(project);
  SgSourceFile *file = onlyFile(project);
  requireRoutines(file);

  SgProject *copy = SageInterface::deepCopy(project);
  requireRoutines(onlyFile(copy));

  file->get_originalCommandLineArgumentList().push_back(
      "-rex:ast-json-checkpoint=post-omp-construction");
  Rose::AstJson::Options options;
  options.outputDirectory = "json";
  // The files of the project are replaced.
  file = Rose::AstJson::roundTripSourceFile(
      file, Rose::AstJson::Checkpoint::PostOmpConstruction, options);
  requireRoutines(file);
  const int status = backend(project);
  ROSE_ASSERT(directives(file->getFileName()) ==
              directives(file->get_unparse_output_filename()));
  return status;
}
