#ifndef OPENMP_CLAUSES_H
#define OPENMP_CLAUSES_H

#include "roupExpressions.h"

#include <string>
#include <vector>

// Builds the clauses of an OpenMP directive.
class OpenMPClauses {
public:
  // See RoupExpressions for the parameters.
  OpenMPClauses(SgPragmaDeclaration *pragma, const std::string &source,
                SgFunctionDeclaration *described = nullptr)
      : OpenMPClauses(pragma, RoupExpressions(pragma, source, described)) {}

  // See DirectiveNames::within.
  OpenMPClauses within(SgDeclarationScope *scope) const {
    return OpenMPClauses(pragma_, expressions_.within(scope));
  }

  // Adds the clauses to the directive in their order.
  void append(SgStatement *directive, const RoupOmpClauseList &trees) const;
  // Stops the compiler if Sage has no node for the clause.
  SgOmpClause *build(const RoupOmpClause &tree) const;

  const RoupExpressions &expressions() const { return expressions_; }
  SgPragmaDeclaration *pragma() const { return pragma_; }

private:
  // Both keep the macros that are in the operands.
  SgExpression *buildExpression(const RoupExpr &tree) const;
  SgExprListExp *buildExpressions(const RoupExprList &trees) const;

  SgExpression *buildImpexType(const RoupOmpImpexType &tree) const;

  OpenMPClauses(SgPragmaDeclaration *pragma, const RoupExpressions &expressions)
      : pragma_(pragma), expressions_(expressions) {}

  template <typename Clause, typename... Rest>
  SgOmpClause *withExpression(const RoupExpr *tree, Rest... rest) const;
  template <typename Clause, typename... Rest>
  SgOmpClause *withVariables(const RoupClauseItemList &items,
                             Rest... rest) const;
  // The enumerators are those of "to" or "from" for each kind of modifier.
  template <typename Clause, typename Kind>
  SgOmpClause *buildMotion(bool is_present, const RoupOmpMapperId *mapper,
                           const RoupDependIteratorList &iterators,
                           const RoupOmpLocatorList &locators, Kind no_modifier,
                           Kind with_present, Kind with_mapper,
                           Kind with_iterator) const;

  SgOmpClause *buildPayload(const RoupOmpClause &tree) const;
  SgOmpClause *buildItems(const RoupOmpClausePayloadItemList &list) const;
  SgOmpClause *
  buildAssumption(const RoupOmpClausePayloadAssumption &tree) const;
  SgOmpClause *
  buildMemoryOrder(const RoupOmpClausePayloadMemoryOrder &tree) const;
  SgOmpClause *buildReduction(const RoupOmpClausePayloadReduction &tree) const;
  SgOmpClause *buildLinear(const RoupOmpClausePayloadLinear &tree) const;
  SgOmpClause *buildMap(const RoupOmpClausePayloadMap &tree) const;
  SgOmpClause *buildDepend(const RoupOmpClausePayloadDepend &tree) const;
  SgOmpClause *buildAffinity(const RoupOmpClausePayloadAffinity &tree) const;
  SgOmpClause *buildDoacross(const RoupOmpClause &tree) const;
  SgOmpClause *buildAllocate(const RoupOmpClausePayloadAllocate &tree) const;
  SgOmpClause *buildAllocator(const RoupOmpAllocator &tree) const;
  SgOmpClause *
  buildUsesAllocators(const RoupUsesAllocatorSpecList &trees) const;
  SgOmpClause *
  buildRequirement(const RoupOmpClausePayloadRequirement &tree) const;
  SgOmpClause *
  buildAdjustArgs(const RoupOmpClausePayloadAdjustArgs &tree) const;
  SgOmpClause *buildAppendArgs(const RoupOmpAppendOperationList &trees) const;
  // Both have a directive name as a modifier of their own.
  SgOmpClause *buildInterop(const RoupOmpClause &tree) const;
  SgOmpClause *buildDepobj(const RoupOmpClause &tree) const;
  SgOmpClause *buildInit(SgOmpInitModifierList *modifiers,
                         const RoupExpr &variable) const;
  SgOmpClause *buildInduction(const RoupOmpClausePayloadInduction &tree) const;
  SgOmpApplyClause *buildApply(const RoupOmpClausePayloadApply &tree) const;
  SgOmpClause *buildVariants(const RoupOmpClause &tree) const;

  // Null if there are no iterators. Otherwise their names are in this scope.
  SgDeclarationScope *
  buildIterators(const RoupDependIteratorList &trees,
                 SgOmpIteratorDefinitionPtrList &definitions) const;
  SgExpression *buildLocator(const RoupOmpLocator &tree) const;
  SgExprListExp *buildLocators(const RoupOmpLocatorList &trees) const;
  SgExprListExp *buildVector(const RoupOmpDoacrossVectorItemList &trees) const;
  void addInteropModifiers(
      SgOmpInitModifierList *list, const RoupOmpInteropTypeList &types,
      const RoupOmpPreferenceSpecificationList &preferences) const;
  std::string spellingOf(const RoupOmpForeignRuntimeIdentifier &tree) const;
  std::string spellingOf(const RoupOmpPreferenceSpecification &tree) const;

  SgPragmaDeclaration *pragma_;
  const RoupExpressions expressions_;
};

// A name that OpenMP defines, or that names something in OpenMP
SgOmpNameExpression *buildOpenMPName(const std::string &name);
// Text that isn't an expression of the program
SgOmpSourceExpression *buildOpenMPSource(const std::string &text);
// The literal with its quotes
std::string spellingOf(const RoupStringLiteral &literal);

SgOmpClause::omp_atomic_default_mem_order_kind_enum
defaultMemoryOrder(RoupMemoryOrder order);

[[noreturn]] void unsupportedInOpenMP(const std::string &what);

#endif
