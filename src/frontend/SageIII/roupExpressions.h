#ifndef ROUP_EXPRESSIONS_H
#define ROUP_EXPRESSIONS_H

#include "directiveExpressions.h"
#include "roup.h"

#include <string>

// Builds the expressions of a directive from the trees of roup.
class RoupExpressions {
public:
  // The source is the text that roup has parsed. It must outlive this object.
  RoupExpressions(SgNode *directive, const std::string &source)
      : expressions_(directive), directive_(directive), source_(source) {}

  SgExpression *build(const RoupExpr &expression) const;
  SgExprListExp *buildList(const RoupExprList &expressions) const;
  // The variables and array sections in a clause
  SgExprListExp *buildList(const RoupClauseItemList &items) const;

private:
  SgExpression *buildLiteral(const RoupLiteral &literal,
                             const std::string &spelling) const;
  SgExpression *buildName(const RoupQualifiedName &name) const;
  SgExpression *buildSizeof(const RoupTypeOrExpression &operand) const;
  SgExpression *buildCast(const RoupExprKindCast &cast) const;
  SgExpression *buildUnary(const RoupExprKindUnary &unary) const;
  SgExpression *buildBinary(DirectiveExpressions::Operator operation,
                            const RoupExpr &left, const RoupExpr &right) const;
  SgExpression *buildSubscript(const RoupExprKindSubscript &subscript) const;
  SgType *buildType(const RoupTypeName &type_name) const;
  SgType *buildType(const RoupCType &type) const;
  std::string spelling(const RoupSpan &span) const;

  const DirectiveExpressions expressions_;
  SgNode *directive_;
  const std::string &source_;
};

std::string stringOf(const RoupString &string);

#endif
