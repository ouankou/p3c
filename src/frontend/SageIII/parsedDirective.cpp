#include "sage3basic.h"

#include "parsedDirective.h"

#include <iostream>

namespace {

RoupHostStandard hostStandard(const SgSourceFile &file) {
  switch (file.get_standard()) {
  case SgFile::e_c89_standard:
  case SgFile::e_c90_standard:
    return ROUP_HOST_STANDARD_C89;
  case SgFile::e_c99_standard:
    return ROUP_HOST_STANDARD_C99;
  case SgFile::e_c11_standard:
    return ROUP_HOST_STANDARD_C11;
  case SgFile::e_c17_standard:
    return ROUP_HOST_STANDARD_C18;
  case SgFile::e_c23_standard:
  case SgFile::e_c2y_standard:
    return ROUP_HOST_STANDARD_C23;
  case SgFile::e_cxx98_standard:
  case SgFile::e_cxx03_standard:
    return ROUP_HOST_STANDARD_CPP98;
  case SgFile::e_cxx11_standard:
    return ROUP_HOST_STANDARD_CPP11;
  case SgFile::e_cxx14_standard:
    return ROUP_HOST_STANDARD_CPP14;
  case SgFile::e_cxx17_standard:
    return ROUP_HOST_STANDARD_CPP17;
  case SgFile::e_cxx20_standard:
    return ROUP_HOST_STANDARD_CPP20;
  case SgFile::e_cxx23_standard:
  case SgFile::e_cxx26_standard:
    return ROUP_HOST_STANDARD_CPP23;
  case SgFile::e_default_standard:
    // What Clang chooses
    return file.get_C_only() || file.get_OpenCL_only()
               ? ROUP_HOST_STANDARD_C18
               : ROUP_HOST_STANDARD_CPP17;
  }
  ROSE_ABORT();
}

// Stands in front of the text of a pragma, which doesn't include it
const std::string keyword = "#pragma ";

std::string messageOf(const RoupDiagnostic &diagnostic) {
  return std::string(diagnostic.message.data, diagnostic.message.length);
}

// OpenMP directives may break other rules: programs contain such directives, and
// p3c can still translate them. A clause that the directive doesn't have, or
// has twice, means nothing.
bool isRefused(const RoupDiagnostic &violation) {
  return violation.code == ROUP_DIAGNOSTIC_CODE_CLAUSE_NOT_ALLOWED ||
         violation.code == ROUP_DIAGNOSTIC_CODE_DUPLICATE_CLAUSE;
}

} // namespace

ParsedDirective::ParsedDirective(SgPragmaDeclaration *pragma, Language language)
    : pragma_(pragma), source_(keyword + pragma->get_pragma()->get_pragma()) {
  const SgSourceFile *file = SageInterface::getEnclosingSourceFile(pragma);
  ROSE_ASSERT(file != nullptr);
  const bool is_openacc = language == Language::openacc;
  const RoupHostStandard standard = hostStandard(*file);
  result_.reset(
      is_openacc ? roup_parse_openacc(source_.data(), source_.size(), standard,
                                      ROUP_SOURCE_FORM_PRAGMA, nullptr)
                 : roup_parse_openmp(source_.data(), source_.size(), standard,
                                     ROUP_SOURCE_FORM_PRAGMA, nullptr));
  const RoupDiagnostic *error = result_->error;
  const RoupDiagnostic *problem = error != nullptr ? error
                                  : is_openacc     ? result_->openacc->violation
                                                   : result_->openmp->violation;
  if (problem == nullptr)
    return;
  const Sg_File_Info *position = pragma->get_file_info();
  std::cerr << position->get_filenameString() << ':' << position->get_line()
            << ": ";
  if (problem != error && !is_openacc && !isRefused(*problem)) {
    std::cerr << "warning: '" << source_
              << "' breaks a rule: " << messageOf(*problem) << '\n';
    return;
  }
  const RoupSourceLocation &start = problem->primary.start;
  std::cerr << "in '" << source_ << "'\n"
            << (is_openacc ? "REX_ACC_AST_INVARIANT" : "REX_OMP_AST_INVARIANT")
            << "[parse]: " << start.line << ':' << start.column << ": "
            << messageOf(*problem) << '\n';
  ROSE_ABORT();
}
