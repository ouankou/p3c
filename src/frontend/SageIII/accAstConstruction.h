#ifndef ROSE_ACC_AST_CONSTRUCTION_H
#define ROSE_ACC_AST_CONSTRUCTION_H

#include "parsedDirective.h"

// An OpenACC directive in the source
class OpenACCDirective {
public:
  // Stops the compiler if the pragma isn't a directive, has a clause that
  // means nothing there, or if Sage has no node for it. Warns about other
  // rules that the directive breaks.
  explicit OpenACCDirective(SgPragmaDeclaration *pragma);

  // Replaces the pragma, and the statement that belongs to it, by the statement
  // for the directive.
  void convert() const;

private:
  const RoupAccDirective &tree() const;

  ParsedDirective parsed_;
};

#endif
