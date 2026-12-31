#ifndef OPENMP_DIRECTIVES_H
#define OPENMP_DIRECTIVES_H

#include "openmpClauses.h"
#include "parsedDirective.h"

#include <cstddef>

// An OpenMP directive in the source
class OpenMPDirective {
public:
  // Stops the compiler if the pragma isn't a valid directive.
  explicit OpenMPDirective(SgPragmaDeclaration *pragma);

  SgPragmaDeclaration *pragma() const { return parsed_.pragma(); }
  RoupOmpDirectiveKind kind() const { return tree().kind; }

  // The function behind a directive for a function, or null
  SgFunctionSymbol *findFunction();
  // How many others of its kind the function has before
  void setOrdinal(size_t ordinal) { ordinal_ = ordinal; }

  // Replaces the pragma, and the statement that belongs to it, by the statement
  // for the directive.
  SgStatement *convert() const;

  // Adds the clauses that stand at the end directive to the statement of the
  // begin directive.
  void appendClausesTo(SgStatement *directive) const;

private:
  const RoupOmpDirective &tree() const;
  OpenMPClauses clauses() const;
  SgStatement *buildDeclareSimd(const OpenMPClauses &clauses) const;
  SgStatement *buildDeclareVariant(const OpenMPClauses &clauses) const;
  SgStatement *buildMetadirective(const OpenMPClauses &clauses) const;

  ParsedDirective parsed_;
  // Null for most directives
  SgFunctionSymbol *function_ = nullptr;
  size_t ordinal_ = 0;
};

// A directive that stands in a clause of another one. It has no body.
SgStatement *buildOpenMPVariant(const RoupOmpDirective &tree,
                                const OpenMPClauses &clauses);

#endif
