#ifndef ROSE_ACC_AST_CONSTRUCTION_H
#define ROSE_ACC_AST_CONSTRUCTION_H

#include <memory>
#include <string>

class SgPragmaDeclaration;
struct RoupAccDirective;
struct RoupParseResult;

// An OpenACC directive in the source, as roup has parsed it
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
  struct Free {
    void operator()(const RoupParseResult *result) const;
  };

  const RoupAccDirective &tree() const;

  SgPragmaDeclaration *pragma_;
  std::string source_;
  std::unique_ptr<const RoupParseResult, Free> result_;
};

#endif
