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

std::vector<std::string> macroSpellings(const SgPragmaDeclaration *pragma,
                                        const std::vector<RoupSpan> &parts) {
  const SgPragmaDeclaration::cxx_macro_expansion_list &macros =
      pragma->get_cxx_macro_expansions();
  std::vector<std::string> spellings;
  if (macros.empty() || parts.empty())
    return spellings;
  const auto beginOf = [](const RoupSpan &part) {
    return part.start.byte_offset - keyword.size();
  };
  const auto endOf = [](const RoupSpan &part) {
    return part.end.byte_offset - keyword.size();
  };
  // Between the macros, both texts are the same. The frontend adds a space
  // behind each macro.
  const auto sourceOffset = [&macros](size_t offset) {
    size_t source = offset;
    for (const auto &macro : macros)
      if (macro.end < offset)
        source = macro.source_end + (offset - macro.end - 1);
    return source;
  };
  bool has_macro = false;
  for (size_t index = 0; index < parts.size(); ++index) {
    const size_t begin = beginOf(parts[index]);
    size_t end = endOf(parts[index]);
    const SgPragmaDeclaration::cxx_macro_expansion *first = nullptr;
    const SgPragmaDeclaration::cxx_macro_expansion *last = nullptr;
    for (const auto &macro : macros) {
      if (macro.end <= begin || macro.begin >= end)
        continue;
      has_macro = true;
      // The macro can stand for the next parts, too.
      while (macro.end > end && index + 1 < parts.size() &&
             beginOf(parts[index + 1]) < macro.end)
        end = endOf(parts[++index]);
      if (macro.begin < begin || macro.end > end)
        return {};
      if (macro.begin == begin)
        first = &macro;
      last = macro.end == end ? &macro : nullptr;
    }
    const size_t source_begin =
        first != nullptr ? first->source_begin : sourceOffset(begin);
    const size_t source_end =
        last != nullptr ? last->source_end : sourceOffset(end);
    spellings.push_back(pragma->get_cxx_source_text().substr(
        source_begin, source_end - source_begin));
  }
  if (!has_macro)
    spellings.clear();
  return spellings;
}
