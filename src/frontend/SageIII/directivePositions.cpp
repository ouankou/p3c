#include "directivePositions.h"

#include "sage3basic.h"
#include "sageBuilder.h"

#include <iostream>

using namespace SageInterface;

namespace {

bool hasUsableSourceLocation(const Sg_File_Info *info) {
  return info != nullptr && info->get_line() > 0 && !info->isTransformation() &&
         !info->isCompilerGenerated() &&
         !info->isSourcePositionUnavailableInFrontend() &&
         info->get_physical_file_id() >= 0 && info->get_physical_line() > 0;
}

// The statement that a directive applies to
SgStatement *findBody(SgOmpBodyStatement *directive) {
  if (directive->get_source_form_is_combined())
    if (auto *nested = isSgOmpBodyStatement(directive->get_body()))
      return findBody(nested);
  return directive->get_body();
}

void validateConvertedOpenMPStatementLocation(SgPragmaDeclaration *pragma,
                                              SgStatement *statement) {
  if (pragma == nullptr || statement == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[converted-location]: null pragma or "
                 "statement\n";
    ROSE_ABORT();
  }

  SgLocatedNode *located_pragma = isSgLocatedNode(pragma);
  SgLocatedNode *located_statement = isSgLocatedNode(statement);
  if (located_pragma == nullptr || located_statement == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[converted-location]: directive or "
                 "converted statement is not located\n";
    ROSE_ABORT();
  }

  const Sg_File_Info *pragma_start = located_pragma->get_startOfConstruct();
  Sg_File_Info *file_info = located_statement->get_file_info();
  Sg_File_Info *start = located_statement->get_startOfConstruct();
  Sg_File_Info *end = located_statement->get_endOfConstruct();
  if (!hasUsableSourceLocation(pragma_start) ||
      !hasUsableSourceLocation(file_info) || !hasUsableSourceLocation(start) ||
      !hasUsableSourceLocation(end)) {
    std::cerr << "REX_OMP_AST_INVARIANT[converted-location]: converted "
                 "directive has no complete exact source range\n";
    ROSE_ABORT();
  }
  if (start->get_filenameString() != pragma_start->get_filenameString() ||
      start->get_line() != pragma_start->get_line() ||
      start->get_col() != pragma_start->get_col() ||
      file_info->get_filenameString() != start->get_filenameString() ||
      file_info->get_line() != start->get_line() ||
      file_info->get_col() != start->get_col()) {
    std::cerr << "REX_OMP_AST_INVARIANT[converted-location]: converted "
                 "directive does not start at its exact pragma: node="
              << statement->class_name()
              << " pragma=" << pragma_start->get_filenameString() << ':'
              << pragma_start->get_line() << ':' << pragma_start->get_col()
              << " start=" << start->get_filenameString() << ':'
              << start->get_line() << ':' << start->get_col()
              << " file-info=" << file_info->get_filenameString() << ':'
              << file_info->get_line() << ':' << file_info->get_col() << '\n';
    ROSE_ABORT();
  }
  if (start->get_parent() != statement || end->get_parent() != statement ||
      file_info->get_parent() != statement) {
    std::cerr << "REX_OMP_AST_INVARIANT[converted-location]: source file "
                 "information has the wrong structural owner\n";
    ROSE_ABORT();
  }
}

} // namespace

void copyStartFileInfo(SgNode *src, SgNode *dest) {
  ROSE_ASSERT(src && dest);
  // same src and dest, no copy is needed
  if (src == dest)
    return;

  SgLocatedNode *lsrc = isSgLocatedNode(src);
  ROSE_ASSERT(lsrc);
  SgLocatedNode *ldest = isSgLocatedNode(dest);
  ROSE_ASSERT(ldest);
  if (!hasUsableSourceLocation(lsrc->get_startOfConstruct())) {
    std::cerr << "REX_OMP_AST_INVARIANT[source-start]: directive source has "
                 "no exact start location\n";
    ROSE_ABORT();
  }
  if (auto *declaration = isSgDeclarationStatement(dest)) {
    auto *source = isSgDeclarationStatement(src);
    ASSERT_not_null(source);
    ROSE_ASSERT(!declaration->get_translation_unit_source_order().has_value());
    const auto &order = source->get_translation_unit_source_order();
    if (order.has_value())
      declaration->initialize_translation_unit_source_order(*order);
  }
  Sg_File_Info *copy = new Sg_File_Info(*(lsrc->get_startOfConstruct()));
  ROSE_ASSERT(copy != NULL);

  // delete old start of construct
  Sg_File_Info *old_info = ldest->get_startOfConstruct();
  Sg_File_Info *old_file_info = ldest->get_file_info();
  if (old_info)
    delete (old_info);
  if (old_file_info != nullptr && old_file_info != old_info) {
    delete old_file_info;
  }

  ldest->set_startOfConstruct(copy);
  ldest->set_file_info(copy);
  copy->set_parent(ldest);
  ROSE_ASSERT(lsrc->get_startOfConstruct()->get_filenameString() ==
              ldest->get_startOfConstruct()->get_filenameString());
  ROSE_ASSERT(lsrc->get_startOfConstruct()->get_line() ==
              ldest->get_startOfConstruct()->get_line());
  ROSE_ASSERT(lsrc->get_startOfConstruct()->get_col() ==
              ldest->get_startOfConstruct()->get_col());

  ROSE_ASSERT(lsrc->get_startOfConstruct()->get_filenameString() ==
              ldest->get_file_info()->get_filenameString());
  ROSE_ASSERT(lsrc->get_startOfConstruct()->get_line() ==
              ldest->get_file_info()->get_line());
  ROSE_ASSERT(lsrc->get_startOfConstruct()->get_col() ==
              ldest->get_file_info()->get_col());

  ROSE_ASSERT(ldest->get_file_info() == copy);
}

void copyEndFileInfo(SgNode *src, SgNode *dest) {
  ROSE_ASSERT(src && dest);

  if (SgOmpBodyStatement *body_stmt = isSgOmpBodyStatement(dest)) {
    if (body_stmt->get_body() != NULL) {
      src = body_stmt->get_body();
    }
  }

  // same src and dest, no copy is needed
  if (src == dest)
    return;

  SgLocatedNode *lsrc = isSgLocatedNode(src);
  ROSE_ASSERT(lsrc);
  SgLocatedNode *ldest = isSgLocatedNode(dest);
  ROSE_ASSERT(ldest);
  if (!hasUsableSourceLocation(lsrc->get_endOfConstruct())) {
    std::cerr << "REX_OMP_AST_INVARIANT[source-end]: " << lsrc->class_name()
              << " used as the end boundary for " << ldest->class_name()
              << " has no exact end location";
    if (lsrc->get_startOfConstruct() != nullptr) {
      std::cerr << " (start "
                << lsrc->get_startOfConstruct()->get_filenameString() << ":"
                << lsrc->get_startOfConstruct()->get_line() << ":"
                << lsrc->get_startOfConstruct()->get_col() << ")";
    }
    std::cerr << "\n";
    ROSE_ABORT();
  }

  if (ldest->get_file_info() != nullptr &&
      ldest->get_file_info()->isTransformation()) {
    std::cerr << "REX_OMP_AST_INVARIANT[source-end-role]: cannot attach a "
                 "lexical end to a transformation start\n";
    ROSE_ABORT();
  }

  Sg_File_Info *copy = new Sg_File_Info(*(lsrc->get_endOfConstruct()));
  ROSE_ASSERT(copy != NULL);

  // delete old start of construct
  Sg_File_Info *old_info = ldest->get_endOfConstruct();
  if (old_info)
    delete (old_info);

  ldest->set_endOfConstruct(copy);
  copy->set_parent(ldest);

  ROSE_ASSERT(lsrc->get_endOfConstruct()->get_filenameString() ==
              ldest->get_endOfConstruct()->get_filenameString());
  ROSE_ASSERT(lsrc->get_endOfConstruct()->get_line() ==
              ldest->get_endOfConstruct()->get_line());
  ROSE_ASSERT(lsrc->get_endOfConstruct()->get_col() ==
              ldest->get_endOfConstruct()->get_col());
  ROSE_ASSERT(ldest->get_endOfConstruct() == copy);
  if (ldest->get_file_info() != nullptr) {
    ROSE_ASSERT(ldest->get_endOfConstruct()->isTransformation() ==
                ldest->get_file_info()->isTransformation());
  }
}

void initializeDirectiveStatement(SgStatement *statement) {
  if (statement == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[generated-statement]: null OpenMP "
                 "statement\n";
    ROSE_ABORT();
  }

  SgLocatedNode *located = isSgLocatedNode(statement);
  if (located == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[generated-statement]: OpenMP "
                 "statement is not a located node\n";
    ROSE_ABORT();
  }

  // A directive in a class isn't a member that has an access.
  if (auto *directive = isSgDeclarationStatement(statement)) {
    SgAccessModifier &access =
        directive->get_declarationModifier().get_accessModifier();
    access.setNotApplicable();
    access.set_is_explicit(false);
  }

  Sg_File_Info *file_info = located->get_file_info();
  Sg_File_Info *start = located->get_startOfConstruct();
  Sg_File_Info *end = located->get_endOfConstruct();
  const bool all_locations_missing =
      file_info == nullptr && start == nullptr && end == nullptr;
  const bool any_location_missing =
      file_info == nullptr || start == nullptr || end == nullptr;
  if (all_locations_missing) {
    setSourcePositionAsTransformation(located);
    file_info = located->get_file_info();
    start = located->get_startOfConstruct();
    end = located->get_endOfConstruct();
  } else if (any_location_missing) {
    std::cerr << "REX_OMP_AST_INVARIANT[generated-statement-location]: "
                 "OpenMP statement has a partially initialized source range\n";
    ROSE_ABORT();
  }

  if (file_info == nullptr || start == nullptr || end == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[generated-statement-location]: "
                 "OpenMP statement has no complete source range\n";
    ROSE_ABORT();
  }

  const bool has_source_anchor = hasUsableSourceLocation(file_info) ||
                                 hasUsableSourceLocation(start) ||
                                 hasUsableSourceLocation(end);
  if (!has_source_anchor) {
    file_info->setTransformation();
    start->setTransformation();
    end->setTransformation();
    located->setTransformation();
  }

  file_info->setOutputInCodeGeneration();
  start->setOutputInCodeGeneration();
  end->setOutputInCodeGeneration();
  located->setOutputInCodeGeneration();
  located->markAsModified();

  if (SgOmpBodyStatement *omp_body = isSgOmpBodyStatement(statement)) {
    SgStatement *body = omp_body->get_body();
    SgLocatedNode *located_body = isSgLocatedNode(body);
    if (body != nullptr &&
        (located_body == nullptr || located_body->get_file_info() == nullptr ||
         located_body->get_startOfConstruct() == nullptr ||
         located_body->get_endOfConstruct() == nullptr)) {
      std::cerr << "REX_OMP_AST_INVARIANT[generated-statement-body]: OpenMP "
                   "body has no complete frontend source range\n";
      ROSE_ABORT();
    }
  }

  statement->markAsModified();
}

void placeAtPragma(SgPragmaDeclaration *pragma, SgStatement *statement) {
  setOneSourcePositionForTransformation(statement);
  if (auto *directive = isSgOmpBodyStatement(statement))
    if (auto *nested = isSgOmpBodyStatement(directive->get_body()))
      if (directive->get_source_form_is_combined())
        placeAtPragma(pragma, nested);
  copyStartFileInfo(pragma, statement);
  copyEndFileInfo(pragma, statement);
  initializeDirectiveStatement(statement);
  validateConvertedOpenMPStatementLocation(pragma, statement);
}

void replacePragma(SgPragmaDeclaration *pragma, SgStatement *statement) {
  // The statement needs its place in the tree before it can take over the
  // comments.
  replaceStatement(pragma, statement);
  auto *directive = isSgOmpBodyStatement(statement);
  if (directive != nullptr && directive->get_body() != nullptr)
    movePreprocessingInfo(pragma, findBody(directive), PreprocessingInfo::after,
                          PreprocessingInfo::before, true);
  movePreprocessingInfo(pragma, statement);
  validateConvertedOpenMPStatementLocation(pragma, statement);
}
