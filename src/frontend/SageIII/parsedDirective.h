#ifndef PARSED_DIRECTIVE_H
#define PARSED_DIRECTIVE_H

#include "roup.h"

#include <memory>
#include <string>
#include <vector>

class SgPragmaDeclaration;

// The text of a directive and the tree that roup makes of it
class ParsedDirective {
public:
  enum class Language { openacc, openmp };

  // Stops the compiler if the pragma isn't a directive, or breaks a rule of
  // OpenACC. An OpenMP directive can have a clause that means nothing there,
  // which stops the compiler, too. Other rules of OpenMP give a warning.
  ParsedDirective(SgPragmaDeclaration *pragma, Language language);

  SgPragmaDeclaration *pragma() const { return pragma_; }
  // The positions in the tree refer to this text.
  const std::string &source() const { return source_; }
  const RoupParseResult &result() const { return *result_; }

private:
  struct FreeResult {
    void operator()(const RoupParseResult *result) const { roup_free(result); }
  };

  SgPragmaDeclaration *pragma_;
  std::string source_;
  std::unique_ptr<const RoupParseResult, FreeResult> result_;
};

// What the program has in place of neighboring parts of a directive with macros.
// One macro can stand for several parts. The result is empty if there are no
// macros in the parts, or if a macro stands for more than the parts.
std::vector<std::string>
macroSpellings(const SgPragmaDeclaration *pragma,
               const std::vector<RoupSpan> &parts);

#endif
