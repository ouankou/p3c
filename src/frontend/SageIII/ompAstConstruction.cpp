#include "ompAstConstruction.h"

#include "accAstConstruction.h"
#include "directivePositions.h"
#include "openmpDataEnvironment.h"
#include "openmpDirectives.h"
#include "openmpVariantFunctions.h"

#include "astJson/sageAstJson.h"
#include "ompSupport.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace SageInterface;

namespace {

[[noreturn]] void fail(const char *category, const std::string &detail) {
  std::cerr << "REX_OMP_AST_INVARIANT[" << category << "]: " << detail << '\n';
  ROSE_ABORT();
}

void markOpenMPSourceFileAsModified(SgSourceFile *source_file) {
  if (source_file == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[source-file]: cannot mark a null "
                 "source file as modified\n";
    ROSE_ABORT();
  }

  SgGlobal *global_scope = source_file->get_globalScope();
  if (global_scope == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[source-file]: OpenMP source file has "
                 "no global scope\n";
    ROSE_ABORT();
  }

  if (global_scope->get_file_info() != nullptr) {
    global_scope->get_file_info()->setOutputInCodeGeneration();
  }
  if (global_scope->get_startOfConstruct() != nullptr) {
    global_scope->get_startOfConstruct()->setOutputInCodeGeneration();
  }
  if (global_scope->get_endOfConstruct() != nullptr) {
    global_scope->get_endOfConstruct()->setOutputInCodeGeneration();
  }

  global_scope->setOutputInCodeGeneration();
  global_scope->markAsModified();
}

// The directives of a file in their order
class Directives {
public:
  explicit Directives(SgSourceFile *file);

  bool isEmpty() const { return directives_.empty(); }
  // Replaces the pragmas by statements.
  void convert() const;

private:
  // One of the first two
  struct Directive {
    std::unique_ptr<const OpenACCDirective> openacc;
    std::unique_ptr<OpenMPDirective> openmp;
    // For "begin metadirective"
    std::unique_ptr<const OpenMPDirective> end;
  };

  void add(SgPragmaDeclaration *pragma);
  void addOpenMP(SgPragmaDeclaration *pragma);
  void findVariants();
  void findFunctions();

  SgSourceFile *const file_;
  std::vector<Directive> directives_;
  // Directives that wait for their end directive
  std::vector<size_t> open_;
};

Directives::Directives(SgSourceFile *file) : file_(file) {
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgPragmaDeclaration))
    add(isSgPragmaDeclaration(node));
  if (!open_.empty())
    fail("paired-end", "required C/C++ OpenMP end directive is missing");
  findVariants();
  findFunctions();
}

void Directives::add(SgPragmaDeclaration *pragma) {
  // The preprocessor of the output handles these.
  if (pragma->get_cxx_pragma_payload_kind() ==
      SgPragmaDeclaration::e_cxx_pragma_source_file_only) {
    if (isSgGlobal(pragma->get_scope()) == nullptr ||
        pragma->get_cxx_source_text().empty())
      fail("source-file-only-pragma",
           "typed preprocessing-only pragma has no exact global source owner "
           "or payload");
    return;
  }
  const std::string text = pragma->get_pragma()->get_pragma();
  const std::string space = " \t";
  const size_t start = std::min(text.find_first_not_of(space), text.size());
  const std::string family =
      text.substr(start, text.find_first_of(space, start) - start);
  if (family == "omp" && file_->get_openmp())
    addOpenMP(pragma);
  else if (family == "acc" && file_->get_openacc())
    directives_.push_back(
        {std::make_unique<const OpenACCDirective>(pragma), nullptr, nullptr});
}

void Directives::addOpenMP(SgPragmaDeclaration *pragma) {
  auto directive = std::make_unique<OpenMPDirective>(pragma);
  if (directive->kind() == ROUP_OMP_DIRECTIVE_KIND_END_METADIRECTIVE) {
    if (open_.empty())
      fail("paired-end", "unmatched C/C++ OpenMP end directive");
    directives_[open_.back()].end = std::move(directive);
    open_.pop_back();
    return;
  }
  if (directive->kind() == ROUP_OMP_DIRECTIVE_KIND_BEGIN_METADIRECTIVE)
    open_.push_back(directives_.size());
  directives_.push_back({nullptr, std::move(directive), nullptr});
}

void Directives::findVariants() {
  std::vector<VariantRegion> regions;
  std::vector<SgPragmaDeclaration *> open;
  for (const Directive &entry : directives_) {
    if (entry.openmp == nullptr)
      continue;
    const RoupOmpDirectiveKind kind = entry.openmp->kind();
    if (kind == ROUP_OMP_DIRECTIVE_KIND_BEGIN_DECLARE_VARIANT) {
      open.push_back(entry.openmp->pragma());
    } else if (kind == ROUP_OMP_DIRECTIVE_KIND_END_DECLARE_VARIANT) {
      if (open.empty())
        fail("paired-end", "unmatched C/C++ OpenMP end directive");
      regions.push_back({open.back(), entry.openmp->pragma()});
      open.pop_back();
    }
  }
  if (!open.empty())
    fail("paired-end", "required C/C++ OpenMP end directive is missing");
  separateVariants(file_, regions);
}

// Some directives belong to a function, which can have several of a kind.
void Directives::findFunctions() {
  std::map<std::pair<RoupOmpDirectiveKind, SgFunctionSymbol *>, size_t> counts;
  for (const Directive &entry : directives_)
    if (entry.openmp != nullptr)
      if (SgFunctionSymbol *function = entry.openmp->findFunction())
        entry.openmp->setOrdinal(counts[{entry.openmp->kind(), function}]++);
}

// Makes one statement of those between a directive and its end.
void joinBody(SgPragmaDeclaration *begin, SgPragmaDeclaration *end) {
  std::vector<SgStatement *> statements;
  for (SgStatement *next = getNextStatement(begin); next != end;
       next = getNextStatement(next)) {
    if (next == nullptr)
      fail("paired-end", "mismatched C/C++ OpenMP begin/end directives");
    statements.push_back(next);
  }
  if (statements.empty())
    fail("paired-body", "matched begin/end pragmas have no structured body");
  if (statements.size() == 1)
    return;
  SgBasicBlock *block = SageBuilder::buildBasicBlock();
  initializeDirectiveStatement(block);
  copyStartFileInfo(begin, block);
  copyEndFileInfo(end, block);
  for (SgStatement *statement : statements)
    detachUnchangedStatement(statement);
  insertStatementAfter(begin, block, false);
  appendStatementList(statements, block);
}

void Directives::convert() const {
  // Each deletion searches the whole AST for references.
  SageInterface::DeletionBatch discarded;
  // A directive can be the body of the one before it.
  for (auto entry = directives_.rbegin(); entry != directives_.rend();
       ++entry) {
    if (entry->openacc != nullptr) {
      entry->openacc->convert();
      continue;
    }
    if (entry->end == nullptr) {
      entry->openmp->convert();
      continue;
    }
    SgPragmaDeclaration *end = entry->end->pragma();
    joinBody(entry->openmp->pragma(), end);
    SgStatement *statement = entry->openmp->convert();
    entry->end->appendClausesTo(statement);
    statement->set_directive_end_kind(SgStatement::e_directive_end_explicit);
    removeStatement(end);
  }
}

void roundTrip(SgSourceFile *&file, Rose::AstJson::Checkpoint checkpoint) {
  if (Rose::AstJson::checkpointEnabled(file, checkpoint))
    file = Rose::AstJson::roundTripSourceFile(file, checkpoint);
}

} // namespace

namespace OmpSupport {

void processOpenMP(SgSourceFile *&file) {
  ROSE_ASSERT(file != nullptr);
  const bool has_openmp = file->get_openmp();
  const bool has_openacc = file->get_openacc();
  if (file->get_openmp_processed() || (!has_openmp && !has_openacc))
    return;
  const bool is_openmp_parsed_only =
      has_openmp && file->get_openmp_parse_only();
  const bool is_openacc_parsed_only =
      has_openacc && file->get_openacc_parse_only();
  if ((is_openmp_parsed_only && has_openacc && !is_openacc_parsed_only) ||
      (is_openacc_parsed_only && has_openmp && !is_openmp_parsed_only)) {
    std::cerr << "REX_DIRECTIVE_MODE_INVARIANT: parse-only and AST-building "
                 "OpenMP/OpenACC modes cannot be mixed in one source file\n";
    ROSE_ABORT();
  }

  {
    const Directives directives(file);
    if (is_openmp_parsed_only || is_openacc_parsed_only) {
      file->set_openmp_processed(true);
      return;
    }
    directives.convert();
    if (has_openmp) {
      completeTaskDataEnvironments(file);
      validateCopyprivateClauses(file);
    }
    if (!directives.isEmpty())
      markOpenMPSourceFileAsModified(file);
  }
  roundTrip(file, Rose::AstJson::Checkpoint::PostOmpConstruction);
  if (file->get_openmp_ast_only()) {
    file->set_openmp_processed(true);
    return;
  }

  // From here on the program is transformed.
  const SgNode::SourceStateTransformation transformation;
  analyze_omp(file);
  if (!file->get_openmp_analyzing()) {
    separateFromPreprocessor(file);
    lower_omp(file);
    roundTrip(file, Rose::AstJson::Checkpoint::PostOmpLowering);
  }
  file->set_openmp_processed(true);
}

} // namespace OmpSupport
